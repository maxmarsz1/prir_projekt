#include "verifier.hpp"

#include <iostream>
#include <string>
#include <omp.h>
#include <iomanip>

void print_usage(const char* prog_name) {
    std::cout << "Programowanie Rownolegle i Rozproszone - Temat C09\n"
              << "Weryfikator Spojnosci Plikow SHA-256 (OpenMP)\n\n"
              << "Uzycie:\n"
              << "  " << prog_name << " --mode <create|check> --dir <sciezka> [opcje]\n\n"
              << "Opcje:\n"
              << "  --mode <create|check>         Tryb dzialania (create: utworz manifest, check: weryfikuj)\n"
              << "  --dir <sciezka>               Katalog ze zbiorem plikow\n"
              << "  --manifest <plik>             Sciezka do pliku manifestu (domyslnie: manifest.sha256)\n"
              << "  --threads <n>                 Liczba watkow OpenMP (domyslnie: maks. dostepna w systemie)\n"
              << "  --schedule <static|dynamic|lpt> Strategia podzialu zadan (domyslnie: dynamic)\n"
              << "  --help                        Wyswietla te pomoc\n\n"
              << "Przyklady:\n"
              << "  " << prog_name << " --mode create --dir ./test_dir --threads 4 --schedule dynamic\n"
              << "  " << prog_name << " --mode check  --dir ./test_dir --threads 4 --schedule dynamic\n";
}

int main(int argc, char* argv[]) {
    std::string mode = "";
    std::string dir_path = "";
    std::string manifest_file = "manifest.sha256";
    int threads = omp_get_max_threads();
    ScheduleStrategy strategy = ScheduleStrategy::DYNAMIC;
    std::string strat_str = "dynamic";

    // Parsowanie argumentów wiersza poleceń
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--mode" && i + 1 < argc) {
            mode = argv[++i];
        } else if (arg == "--dir" && i + 1 < argc) {
            dir_path = argv[++i];
        } else if (arg == "--manifest" && i + 1 < argc) {
            manifest_file = argv[++i];
        } else if (arg == "--threads" && i + 1 < argc) {
            threads = std::stoi(argv[++i]);
        } else if (arg == "--schedule" && i + 1 < argc) {
            strat_str = argv[++i];
            if (strat_str == "static") {
                strategy = ScheduleStrategy::STATIC;
            } else if (strat_str == "dynamic") {
                strategy = ScheduleStrategy::DYNAMIC;
            } else if (strat_str == "lpt") {
                strategy = ScheduleStrategy::LPT_DYNAMIC;
            } else {
                std::cerr << "Nieznana strategia podzialu: " << strat_str << ". Uzyj static, dynamic lub lpt.\n";
                return 1;
            }
        } else if (arg == "--help" || arg == "-h") {
            print_usage(argv[0]);
            return 0;
        }
    }

    if (mode.empty() || dir_path.empty()) {
        std::cerr << "Blad: Brak wymaganych parametrow --mode oraz --dir.\n\n";
        print_usage(argv[0]);
        return 1;
    }

    std::cout << "========================================================\n"
              << " PRIR C09: Sumy kryptograficzne i weryfikacja plikow\n"
              << "========================================================\n"
              << " Tryb:              " << mode << "\n"
              << " Katalog:           " << dir_path << "\n"
              << " Plik manifestu:    " << manifest_file << "\n"
              << " Liczba watkow:     " << threads << "\n"
              << " Strategia:         " << strat_str << "\n"
              << "========================================================\n\n";

    if (mode == "create") {
        std::cout << "[*] Generowanie manifestu integralnosci...\n";
        auto stats = VerifierEngine::create_manifest(dir_path, manifest_file, threads, strategy);

        std::cout << "\n[+] Manifest zapisany pomyslnie do: " << manifest_file << "\n"
                  << "--------------------------------------------------------\n"
                  << " Liczba przetworzonych plikow: " << stats.total_files << "\n"
                  << " Calkowity rozmiar danych:     " << std::fixed << std::setprecision(2)
                  << (stats.total_bytes / (1024.0 * 1024.0)) << " MB\n"
                  << " Czas wykonania:               " << std::setprecision(4)
                  << stats.elapsed_seconds << " s\n"
                  << " Przepustowosc obliczen:       " << std::setprecision(2)
                  << stats.throughput_mb_s << " MB/s\n"
                  << " Predkosc przetwarzania:       " << std::setprecision(1)
                  << stats.files_per_second << " pliki/s\n"
                  << "--------------------------------------------------------\n";
    } else if (mode == "check") {
        std::cout << "[*] Weryfikacja integralnosci zbioru plikow...\n";
        auto report = VerifierEngine::verify_manifest(dir_path, manifest_file, threads, strategy);

        std::cout << "\n================ WYNIKI WERYFIKACJI ================\n";
        for (const auto& file : report.ok_files) {
            std::cout << " [  OK   ] " << file << "\n";
        }
        for (const auto& file : report.modified_files) {
            std::cout << " [MODIFIED] " << file << "\n";
        }
        for (const auto& file : report.missing_files) {
            std::cout << " [MISSING ] " << file << "\n";
        }
        for (const auto& file : report.new_files) {
            std::cout << " [  NEW   ] " << file << "\n";
        }

        std::cout << "----------------------------------------------------\n"
                  << " Podsumowanie:\n"
                  << "   Pliki poprawne (OK):      " << report.ok_files.size() << "\n"
                  << "   Pliki zmienione (MODIFIED): " << report.modified_files.size() << "\n"
                  << "   Pliki brakujace (MISSING):  " << report.missing_files.size() << "\n"
                  << "   Pliki nowe (NEW):           " << report.new_files.size() << "\n"
                  << "----------------------------------------------------\n"
                  << " Czas weryfikacji:             " << std::fixed << std::setprecision(4)
                  << report.stats.elapsed_seconds << " s\n"
                  << " Przepustowosc:                " << std::setprecision(2)
                  << report.stats.throughput_mb_s << " MB/s\n"
                  << "----------------------------------------------------\n";

        if (report.modified_files.empty() && report.missing_files.empty() && report.new_files.empty()) {
            std::cout << "\n>>> STATUS: INTEGRALNOSC ZACHOWANA (SUKCES) <<<\n\n";
        } else {
            std::cout << "\n>>> STATUS: WYKRYTO NARUSZENIE INTEGRALNOSCI! <<<\n\n";
            return 2;
        }
    } else {
        std::cerr << "Blad: Nieznany tryb '" << mode << "'. Wybierz 'create' lub 'check'.\n";
        return 1;
    }

    return 0;
}
