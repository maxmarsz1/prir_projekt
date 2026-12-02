#pragma once

#include "manifest.hpp"
#include <string>
#include <vector>
#include <chrono>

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
    static ExecutionStats create_manifest(
        const std::string& directory_path,
        const std::string& manifest_output_path,
        int num_threads,
        ScheduleStrategy strategy
    );
    
    static VerificationReport verify_manifest(
        const std::string& directory_path,
        const std::string& manifest_input_path,
        int num_threads,
        ScheduleStrategy strategy
    );
};
