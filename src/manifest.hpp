#pragma once

#include <string>
#include <vector>
#include <cstdint>

struct FileRecord {
    std::string relative_path; ///< Ścieżka względna pliku względem przeszukiwanego katalogu bazowego
    uint64_t size_bytes = 0;   ///< Rozmiar pliku w bajtach
    std::string sha256_hex;    ///< 64-znakowy szesnastkowy skrót SHA-256
};

bool save_manifest(const std::string& manifest_path, const std::vector<FileRecord>& records);

bool load_manifest(const std::string& manifest_path, std::vector<FileRecord>& out_records);
