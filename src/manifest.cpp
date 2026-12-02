#include "manifest.hpp"

#include <fstream>
#include <sstream>
#include <algorithm>

bool save_manifest(const std::string& manifest_path, const std::vector<FileRecord>& records) {
    std::ofstream out(manifest_path);
    if (!out.is_open()) {
        return false;
    }

    // Posortowanie rekordów według ścieżki dla determinizmu pliku manifestu
    std::vector<FileRecord> sorted_records = records;
    std::sort(sorted_records.begin(), sorted_records.end(), [](const FileRecord& a, const FileRecord& b) {
        return a.relative_path < b.relative_path;
    });

    for (const auto& rec : sorted_records) {
        out << rec.sha256_hex << "  " << rec.size_bytes << "  " << rec.relative_path << "\n";
    }

    return true;
}

bool load_manifest(const std::string& manifest_path, std::vector<FileRecord>& out_records) {
    std::ifstream in(manifest_path);
    if (!in.is_open()) {
        return false;
    }

    out_records.clear();
    std::string line;
    while (std::getline(in, line)) {
        if (line.empty() || line[0] == '#') {
            continue; // Pomiń puste linie i komentarze
        }

        std::istringstream iss(line);
        FileRecord rec;
        if (iss >> rec.sha256_hex >> rec.size_bytes) {
            // Reszta linii to ścieżka do pliku (z uwzględnieniem ewentualnych spacji w nazwach)
            std::string path_remainder;
            std::getline(iss, path_remainder);
            
            // Usunięcie wiodących spacji
            size_t first_non_space = path_remainder.find_first_not_of(" \t");
            if (first_non_space != std::string::npos) {
                rec.relative_path = path_remainder.substr(first_non_space);
                out_records.push_back(rec);
            }
        }
    }

    return true;
}
