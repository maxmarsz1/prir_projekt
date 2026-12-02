#!/bin/bash
set -e

# 1. Kompilacja
echo -e "\n[1/6] Kompilacja programu za pomoca make..."
make clean > /dev/null 2>&1 || true
make

# 2. Utworzenie srodowiska testowego
TEST_DIR="./test_dataset"
MANIFEST="manifest.sha256"
rm -rf "$TEST_DIR" "$MANIFEST"
mkdir -p "$TEST_DIR/subdir"

echo -e "\n[2/6] Generowanie zbioru testowego w $TEST_DIR..."
# Pusty plik (przypadek brzegowy)
touch "$TEST_DIR/empty_file.txt"
# Kilka malych plikow tekstowych
echo "Hello PRIR 2026!" > "$TEST_DIR/file_small_1.txt"
echo "Algorytm SHA-256 z OpenMP" > "$TEST_DIR/file_small_2.txt"
echo "Podkatalog i zagniezdzone pliki" > "$TEST_DIR/subdir/nested_file.txt"

# Wygenerowanie plikow o wiekszych rozmiarach (np. 10 MB i 20 MB)
dd if=/dev/urandom of="$TEST_DIR/medium_file_10M.bin" bs=1M count=10 status=none
dd if=/dev/urandom of="$TEST_DIR/large_file_20M.bin" bs=1M count=20 status=none

echo "Utworzono zbiór testowy zawierajacy:"
ls -lh "$TEST_DIR"
ls -lh "$TEST_DIR/subdir"

# 3. Wygenerowanie manifestu
echo -e "\n[3/6] Generowanie manifestu z 4 watkami (OpenMP, schedule dynamic)..."
./integrity_verifier --mode create --dir "$TEST_DIR" --manifest "$MANIFEST" --threads 4 --schedule dynamic

echo -e "\nZawartosc wygenerowanego pliku manifestu ($MANIFEST):"
cat "$MANIFEST"

# 4. Weryfikacja bez zmian
echo -e "\n[4/6] Weryfikacja integralnosci przed modyfikacjami..."
./integrity_verifier --mode check --dir "$TEST_DIR" --manifest "$MANIFEST" --threads 4

# 5. Wprowadzenie zmian i test wykrywania
echo -e "\n[5/6] Wprowadzanie zmian w zbiorze plikow..."
echo "Zmiana zawartosci pliku!" >> "$TEST_DIR/file_small_1.txt"
rm "$TEST_DIR/empty_file.txt"
echo "Nowo utworzony plik po wygenerowaniu manifestu" > "$TEST_DIR/new_file.txt"

echo "Uruchomienie weryfikatora (oczekiwane wykrycie MODIFIED, MISSING i NEW):"
set +e
./integrity_verifier --mode check --dir "$TEST_DIR" --manifest "$MANIFEST" --threads 4
set -e

# 6. Porownanie strategii static vs dynamic na zbiorze heterogenicznym
echo -e "\n[6/6] Porownanie strategii OpenMP: static vs dynamic (4 watki)..."
BENCH_DIR="./test_dataset_bench"
BENCH_MANIFEST="manifest_bench.sha256"
rm -rf "$BENCH_DIR" "$BENCH_MANIFEST"
mkdir -p "$BENCH_DIR/big" "$BENCH_DIR/small"

echo "Generowanie zbioru heterogenicznego (4 duze pliki po 40 MB + 200 malych plikow po 4 KB)..."
for i in $(seq 1 4); do
    dd if=/dev/zero of="$BENCH_DIR/big/large_${i}.bin" bs=1M count=40 status=none
done
for i in $(seq 1 200); do
    dd if=/dev/zero of="$BENCH_DIR/small/small_${i}.bin" bs=4K count=1 status=none
done

echo -e "\n--- Test A: schedule(static) ---"
./integrity_verifier --mode create --dir "$BENCH_DIR" --manifest "$BENCH_MANIFEST" --threads 4 --schedule static

echo -e "\n--- Test B: schedule(dynamic) ---"
./integrity_verifier --mode create --dir "$BENCH_DIR" --manifest "$BENCH_MANIFEST" --threads 4 --schedule dynamic

rm -rf "$BENCH_DIR" "$BENCH_MANIFEST"
