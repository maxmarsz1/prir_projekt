#pragma once

#include <string>
#include <vector>
#include <cstdint>

/**
 * @file manifest.hpp
 * @brief Reprezentacja rekordu pliku oraz operacje wejścia/wyjścia na pliku manifestu integralności.
 * 
 * Format manifestu:
 * <hash_sha256>  <rozmiar_w_bajtach>  <sciezka_wzgledna>
 */

struct FileRecord {
    std::string relative_path; ///< Ścieżka względna pliku względem przeszukiwanego katalogu bazowego
    uint64_t size_bytes = 0;   ///< Rozmiar pliku w bajtach
    std::string sha256_hex;    ///< 64-znakowy szesnastkowy skrót SHA-256
};

/**
 * @brief Zapisuje wektor rekordów do pliku manifestu.
 */
bool save_manifest(const std::string& manifest_path, const std::vector<FileRecord>& records);

/**
 * @brief Wczytuje rekordy z pliku manifestu.
 */
bool load_manifest(const std::string& manifest_path, std::vector<FileRecord>& out_records);
