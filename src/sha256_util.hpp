#pragma once

#include <string>
#include <cstdint>

/**
 * @file sha256_util.hpp
 * @brief Pomocnicze funkcje do obliczania sumy kontrolnej SHA-256 z wykorzystaniem biblioteki OpenSSL.
 * 
 * Zgodnie z wytycznymi tematu C09, każde wywołanie SHA-256 posiada niezależny stan kontekstu,
 * co pozwala na bezpieczne i bezkolizyjne wykonywanie obliczeń w wielu wątkach OpenMP jednocześnie.
 */

/**
 * @brief Oblicza skrót SHA-256 dla wskazanego pliku w sposób strumieniowy.
 * 
 * Funkcja otwiera plik w trybie binarnym i przetwarza go fragmentami (bufor 64 KB),
 * co zapobiega nadmiernemu zużyciu pamięci RAM dla dużych plików (> 1 GB)
 * oraz poprawnie obsługuje pliki o zerowym rozmiarze (puste).
 * 
 * @param filepath Ścieżka do pliku.
 * @param out_hash Referencja do łańcucha znaków, w którym zostanie zapisany 64-znakowy hex skrót.
 * @param out_size Referencja do zmiennej, w której zostanie zapisany rozmiar pliku w bajtach.
 * @return true jeśli plik został poprawnie odczytany i zhaszowany, false w przypadku błędu we/wy.
 */
bool compute_file_sha256(const std::string& filepath, std::string& out_hash, uint64_t& out_size);
