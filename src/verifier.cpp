#include "verifier.hpp"
#include "sha256_util.hpp"

#include <algorithm>
#include <filesystem>
#include <iostream>
#include <omp.h>
#include <unordered_map>
#include <unordered_set>

namespace fs = std::filesystem;

namespace {

struct FileItem {
  std::string relative_path;
  std::string absolute_path;
  uint64_t size_bytes = 0;
};

// Funkcja pomocnicza: zbiera listę wszystkich regularnych plików w katalogu
std::vector<FileItem> scan_directory(const std::string &base_dir) {
  std::vector<FileItem> items;
  fs::path base_path = fs::canonical(base_dir);

  for (const auto &entry : fs::recursive_directory_iterator(base_path)) {
    if (entry.is_regular_file()) {
      FileItem item;
      item.absolute_path = entry.path().string();
      item.relative_path = fs::relative(entry.path(), base_path).string();
      std::error_code ec;
      item.size_bytes = entry.file_size(ec);
      if (ec) {
        item.size_bytes = 0;
      }
      items.push_back(item);
    }
  }
  return items;
}

} // anonymous namespace

ExecutionStats
VerifierEngine::create_manifest(const std::string &directory_path,
                                const std::string &manifest_output_path,
                                int num_threads, ScheduleStrategy strategy) {
  ExecutionStats stats;
  stats.num_threads = num_threads;

  // 1. Zeskanowanie katalogu w poszukiwaniu plików
  auto items = scan_directory(directory_path);
  stats.total_files = items.size();

  // 2. Obsługa strategii LPT:
  // Sortowanie plików malejąco według rozmiaru (najdłuższe pliki przetwarzane
  // jako pierwsze)
  if (strategy == ScheduleStrategy::LPT_DYNAMIC) {
    std::sort(items.begin(), items.end(),
              [](const FileItem &a, const FileItem &b) {
                return a.size_bytes > b.size_bytes;
              });
  }

  std::vector<FileRecord> records(items.size());
  std::vector<uint64_t> thread_bytes(num_threads, 0);

  // 3. Równoległe obliczanie sum kontrolnych SHA-256 z wykorzystaniem OpenMP
  const auto start_time = std::chrono::high_resolution_clock::now();

  if (strategy == ScheduleStrategy::STATIC) {
#pragma omp parallel for num_threads(num_threads) schedule(static)
    for (size_t i = 0; i < items.size(); ++i) {
      int tid = omp_get_thread_num();
      std::string hash;
      uint64_t size = 0;
      if (compute_file_sha256(items[i].absolute_path, hash, size)) {
        records[i] = {items[i].relative_path, size, hash};
        thread_bytes[tid] += size;
      }
    }
  } else { // DYNAMIC lub LPT_DYNAMIC
#pragma omp parallel for num_threads(num_threads) schedule(dynamic, 1)
    for (size_t i = 0; i < items.size(); ++i) {
      int tid = omp_get_thread_num();
      std::string hash;
      uint64_t size = 0;
      if (compute_file_sha256(items[i].absolute_path, hash, size)) {
        records[i] = {items[i].relative_path, size, hash};
        thread_bytes[tid] += size;
      }
    }
  }

  const auto end_time = std::chrono::high_resolution_clock::now();
  stats.elapsed_seconds =
      std::chrono::duration<double>(end_time - start_time).count();

  // 4. Zsumowanie przetworzonych bajtów
  stats.total_bytes = 0;
  for (uint64_t b : thread_bytes) {
    stats.total_bytes += b;
  }

  // 5. Obliczenie przepustowości (MB/s oraz pliki/s)
  if (stats.elapsed_seconds > 0.0) {
    stats.throughput_mb_s =
        (static_cast<double>(stats.total_bytes) / (1024.0 * 1024.0)) /
        stats.elapsed_seconds;
    stats.files_per_second =
        static_cast<double>(stats.total_files) / stats.elapsed_seconds;
  }

  // 6. Zapis manifestu na dysk
  save_manifest(manifest_output_path, records);

  return stats;
}

VerificationReport
VerifierEngine::verify_manifest(const std::string &directory_path,
                                const std::string &manifest_input_path,
                                int num_threads, ScheduleStrategy strategy) {
  VerificationReport report;
  report.stats.num_threads = num_threads;

  // 1. Wczytanie manifestu wzorcowego
  std::vector<FileRecord> manifest_records;
  if (!load_manifest(manifest_input_path, manifest_records)) {
    std::cerr << "Blad: Nie udalo sie wczytac manifestu: "
              << manifest_input_path << "\n";
    return report;
  }

  std::unordered_map<std::string, FileRecord> manifest_map;
  for (const auto &rec : manifest_records) {
    manifest_map[rec.relative_path] = rec;
  }

  // 2. Zeskanowanie aktualnego stanu dysku
  auto current_items = scan_directory(directory_path);
  std::unordered_map<std::string, FileItem> disk_map;
  for (const auto &item : current_items) {
    disk_map[item.relative_path] = item;
  }

  // 3. Wykrycie brakujących plików (MISSING)
  std::vector<FileItem> common_items;
  for (const auto &[rel_path, rec] : manifest_map) {
    if (disk_map.find(rel_path) == disk_map.end()) {
      report.missing_files.push_back(rel_path);
    } else {
      common_items.push_back(disk_map[rel_path]);
    }
  }

  // 4. Wykrycie nowo dodanych plików (NEW)
  for (const auto &[rel_path, item] : disk_map) {
    if (manifest_map.find(rel_path) == manifest_map.end()) {
      report.new_files.push_back(rel_path);
    }
  }

  // 5. Obsługa strategii LPT dla wspólnych plików
  if (strategy == ScheduleStrategy::LPT_DYNAMIC) {
    std::sort(common_items.begin(), common_items.end(),
              [](const FileItem &a, const FileItem &b) {
                return a.size_bytes > b.size_bytes;
              });
  }

  // 6. Równoległe przeliczanie sum kontrolnych dla plików istniejących na dysku
  // i w manifeście
  report.stats.total_files = common_items.size();
  std::vector<int> status_flags(common_items.size(), 0); // 0 = OK, 1 = MODIFIED
  std::vector<uint64_t> thread_bytes(num_threads, 0);

  const auto start_time = std::chrono::high_resolution_clock::now();

  if (strategy == ScheduleStrategy::STATIC) {
#pragma omp parallel for num_threads(num_threads) schedule(static)
    for (size_t i = 0; i < common_items.size(); ++i) {
      int tid = omp_get_thread_num();
      std::string current_hash;
      uint64_t current_size = 0;

      if (compute_file_sha256(common_items[i].absolute_path, current_hash,
                              current_size)) {
        thread_bytes[tid] += current_size;
        const auto &expected = manifest_map[common_items[i].relative_path];
        if (current_hash != expected.sha256_hex ||
            current_size != expected.size_bytes) {
          status_flags[i] = 1; // MODIFIED
        }
      } else {
        status_flags[i] = 1;
      }
    }
  } else { // DYNAMIC lub LPT_DYNAMIC
#pragma omp parallel for num_threads(num_threads) schedule(dynamic, 1)
    for (size_t i = 0; i < common_items.size(); ++i) {
      int tid = omp_get_thread_num();
      std::string current_hash;
      uint64_t current_size = 0;

      if (compute_file_sha256(common_items[i].absolute_path, current_hash,
                              current_size)) {
        thread_bytes[tid] += current_size;
        const auto &expected = manifest_map[common_items[i].relative_path];
        if (current_hash != expected.sha256_hex ||
            current_size != expected.size_bytes) {
          status_flags[i] = 1; // MODIFIED
        }
      } else {
        status_flags[i] = 1;
      }
    }
  }

  const auto end_time = std::chrono::high_resolution_clock::now();
  report.stats.elapsed_seconds =
      std::chrono::duration<double>(end_time - start_time).count();

  for (size_t i = 0; i < common_items.size(); ++i) {
    if (status_flags[i] == 0) {
      report.ok_files.push_back(common_items[i].relative_path);
    } else {
      report.modified_files.push_back(common_items[i].relative_path);
    }
  }

  report.stats.total_bytes = 0;
  for (uint64_t b : thread_bytes) {
    report.stats.total_bytes += b;
  }

  if (report.stats.elapsed_seconds > 0.0) {
    report.stats.throughput_mb_s =
        (static_cast<double>(report.stats.total_bytes) / (1024.0 * 1024.0)) /
        report.stats.elapsed_seconds;
    report.stats.files_per_second =
        static_cast<double>(report.stats.total_files) /
        report.stats.elapsed_seconds;
  }

  return report;
}
