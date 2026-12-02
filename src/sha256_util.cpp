#include "sha256_util.hpp"

#include <openssl/evp.h>
#include <fstream>
#include <vector>
#include <iomanip>
#include <sstream>

bool compute_file_sha256(const std::string& filepath, std::string& out_hash, uint64_t& out_size) {
    // 1. Otwarcie pliku w trybie binarnym
    std::ifstream file(filepath, std::ios::binary);
    if (!file.is_open()) {
        return false;
    }

    // 2. Alokacja kontekstu OpenSSL EVP (bezpiecznego dla wątków - każdy wątek ma własny kontekst)
    EVP_MD_CTX* md_ctx = EVP_MD_CTX_new();
    if (!md_ctx) {
        return false;
    }

    if (EVP_DigestInit_ex(md_ctx, EVP_sha256(), nullptr) != 1) {
        EVP_MD_CTX_free(md_ctx);
        return false;
    }

    // 3. Strumieniowe wczytywanie pliku w blokach 64 KB
    // Pozwala to na przetwarzanie plików dowolnej wielkości bez alokacji całego pliku w pamięci RAM.
    constexpr size_t BUFFER_SIZE = 64 * 1024;
    std::vector<char> buffer(BUFFER_SIZE);
    out_size = 0;

    while (file.read(buffer.data(), BUFFER_SIZE) || file.gcount() > 0) {
        std::streamsize bytes_read = file.gcount();
        out_size += static_cast<uint64_t>(bytes_read);
        if (EVP_DigestUpdate(md_ctx, buffer.data(), bytes_read) != 1) {
            EVP_MD_CTX_free(md_ctx);
            return false;
        }
    }

    // 4. Pobranie ostatecznej sumy kontrolnej (32 bajty dla SHA-256)
    unsigned char hash[EVP_MAX_MD_SIZE];
    unsigned int hash_len = 0;
    if (EVP_DigestFinal_ex(md_ctx, hash, &hash_len) != 1) {
        EVP_MD_CTX_free(md_ctx);
        return false;
    }

    EVP_MD_CTX_free(md_ctx);

    // 5. Konwersja surowych bajtów do formatu szesnastkowego (hex lowercase)
    std::ostringstream oss;
    for (unsigned int i = 0; i < hash_len; ++i) {
        oss << std::hex << std::setw(2) << std::setfill('0') << static_cast<int>(hash[i]);
    }
    out_hash = oss.str();

    return true;
}
