# PRIR - Temat C09: Sumy kryptograficzne i weryfikacja zbioru plików

Implementacja weryfikatora integralności zbioru plików w oparciu o algorytm **SHA-256** oraz bibliotekę wielowątkowości **OpenMP** (C++17).

## Zakres i funkcjonalności projektu
Zgodnie z wymaganiami karty C09:
- **Równoległość**: Niezależne przetwarzanie plików w wątkach OpenMP (każdy wątek posiada własny stan kontekstu SHA-256).
- **Obsługa heterogenicznych zbiorów**: Wiele małych plików razem z nielicznymi dużymi.
- **Strategie szeregowania z pomiarem narzutu planowania**:
  - `static`: Równy podział puli plików między wątki.
  - `dynamic`: Dynamiczne przydzielanie partii plików wątkom w miarę ich zwalniania.
  - `lpt`: (*Longest Processing Time*) Posortowanie plików malejąco według rozmiaru przed wykonaniem dynamicznym w celu minimalizacji bezczynności wątków.
- **Obsługa przypadków brzegowych**: Pusty plik (0 bajtów), pliki w podkatalogach.

---

## Wymagania
- Kompilator C++ wspierający C++17 (`g++` $\ge$ 9 lub `clang++`)
- Biblioteka OpenMP (`-fopenmp`)
- Biblioteka OpenSSL (`libcrypto`)
- `make` lub `cmake`

---

## Kompilacja

### Opcja 1: Za pomocą `make` (zalecana, najszybsza)
```bash
make
```

### Opcja 2: Za pomocą `cmake`
```bash
mkdir build && cd build
cmake ..
cmake --build .
```

---

## Uruchomienie i Demonstracja

### Skrypt demonstracyjny (jednoklikowy)
Skrypt tworzy zbiór testowy (w tym pusty plik i pliki binarne), generuje manifest, testuje poprawność, wprowadza modyfikacje i prezentuje raport:
```bash
./run_demo.sh
```

### Ręczne uruchomienie programu

#### 1. Generowanie manifestu integralności (`create`)
```bash
./integrity_verifier --mode create --dir <sciezka_do_katalogu> --manifest manifest.sha256 --threads 4 --schedule dynamic
```

#### 2. Weryfikacja integralności (`check`)
```bash
./integrity_verifier --mode check --dir <sciezka_do_katalogu> --manifest manifest.sha256 --threads 4
```

#### Parametry wiersza poleceń:
- `--mode <create|check>`: Tryb działania programu.
- `--dir <ścieżka>`: Przeszukiwany katalog.
- `--manifest <plik>`: Ścieżka do manifestu (domyślnie `manifest.sha256`).
- `--threads <n>`: Liczba wątków OpenMP (domyślnie maks. rdzeni w systemie).
- `--schedule <static|dynamic|lpt>`: Strategia podziału zadań OpenMP.
