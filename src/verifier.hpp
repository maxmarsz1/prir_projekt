#pragma once

#include "manifest.hpp"
#include <string>
#include <vector>
#include <chrono>

/**
 * @file verifier.hpp
 * @brief Silnik weryfikacji i generowania manifestu z wykorzystaniem biblioteki OpenMP.
 * 
 * Implementuje podział pracy na wątki z obsługą:
 * 1. Szeregowania statycznego (schedule(static)),
 * 2. Szeregowania dynamicznego (schedule(dynamic)),
 * 3. Grupowania/sortowania LPT (Longest Processing Time first - optymalizacja podziału pracy dla plików o zróżnicowanych rozmiarach).
 */

enum class ScheduleStrategy {
    STATIC,      ///< Statyczny podział plików między wątki
    DYNAMIC,     ///< Dynamiczny podział plików w partiach
    LPT_DYNAMIC  ///< Posortowanie plików malejąco wg rozmiaru + szeregowanie dynamiczne (LPT)
};

struct ExecutionStats {
    double elapsed_seconds = 0.0;
    double throughput_mb_s = 0.0;
    double files_per_second = 0.0;
    uint64_t total_bytes = 0;
    size_t total_files = 0;
    int num_threads = 1;
};

struct VerificationReport {
    std::vector<std::string> ok_files;
    std::vector<std::string> modified_files;
    std::vector<std::string> missing_files;
    std::vector<std::string> new_files;
    ExecutionStats stats;
};

class VerifierEngine {
public:
    /**
     * @brief Tworzy manifest dla plików znajdujących się w danym katalogu.
     * 
     * @param directory_path Katalog do przeskanowania.
     * @param manifest_output_path Ścieżka wyjściowa pliku manifestu.
     * @param num_threads Liczba wątków OpenMP.
     * @param strategy Wybrana strategia podziału pracy.
     * @return Statystyki wykonania (czas, przepustowość).
     */
    static ExecutionStats create_manifest(
        const std::string& directory_path,
        const std::string& manifest_output_path,
        int num_threads,
        ScheduleStrategy strategy
    );

    /**
     * @brief Sprawdza integralność plików względem podanego manifestu.
     * 
     * @param directory_path Katalog z plikami do sprawdzenia.
     * @param manifest_input_path Ścieżka do istniejącego pliku manifestu.
     * @param num_threads Liczba wątków OpenMP.
     * @param strategy Wybrana strategia podziału pracy.
     * @return Raport z weryfikacji (OK, MODIFIED, MISSING, NEW) oraz statystyki czasu.
     */
    static VerificationReport verify_manifest(
        const std::string& directory_path,
        const std::string& manifest_input_path,
        int num_threads,
        ScheduleStrategy strategy
    );
};
