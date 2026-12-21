
"""
@file benchmark.py
@brief Automatyczne testowanie wydajności programu obliczającego PI.
@version 1.0
@date 2026

@details Skrypt uruchamia program C++ dla różnych liczb podziałów
i wątków. Zapisuje wyniki do pliku CSV oraz generuje wykres
zależności czasu obliczeń od liczby wątków.
"""

import csv
import os
import re
import subprocess
from pathlib import Path
import matplotlib.pyplot as plt

# ================= KONFIGURACJA =================

# Katalog, w którym znajduje się skrypt.
BASE_DIR = Path(__file__).resolve().parent

# Ścieżki do programu C++ oraz plików wynikowych.
EXE_PATH = BASE_DIR / r"x64\Release\Program.exe"
CSV_PATH = BASE_DIR / "wyniki_pi.csv"
PLOT_PATH = BASE_DIR / "wykres_wydajnosci.png"

# Liczby podziałów całki wykorzystywane w testach.
INTERVALS_LIST = [100_000_000, 1_000_000_000, 3_000_000_000]

# Zakres liczby wątków roboczych.
THREADS_RANGE = range(1, 51)

# ================================================


def parse_output(stdout_text: str):
    """
    @brief Odczytuje wyniki programu C++.

    @details Wyszukuje w standardowym wyjściu programu
    przybliżoną wartość liczby PI oraz czas obliczeń.

    @param stdout_text Tekst ze standardowego wyjścia programu.
    @return Krotka zawierająca wartość PI i czas obliczeń w sekundach.
    @throws ValueError Gdy nie uda się odczytać wyników.
    """
    pi_match = re.search(r"PI:\s*([0-9]+\.[0-9]+)", stdout_text)
    time_match = re.search(r"Czas.*?:\s*([0-9]+\.[0-9]+)", stdout_text)

    if not pi_match or not time_match:
        raise ValueError(f"Brak dopasowania w wyjściu:\n{stdout_text}")

    return float(pi_match.group(1)), float(time_match.group(1))


def main():
    """
    @brief Uruchamia testy wydajności i generuje wykres.

    @details Sprawdza, czy plik wykonywalny istnieje, a następnie
    uruchamia go dla każdej kombinacji liczby podziałów i wątków.
    Zapisuje wyniki do pliku CSV i tworzy wykres w formacie PNG.

    @return None
    @throws FileNotFoundError Gdy nie znaleziono pliku wykonywalnego.
    @throws subprocess.CalledProcessError Gdy program C++ zakończy się błędem.
    @throws ValueError Gdy nie uda się odczytać wyników programu C++.
    """
    print("EXE:", EXE_PATH)
    print("CSV:", CSV_PATH)
    print("PNG:", PLOT_PATH)

    if not EXE_PATH.is_file():
        raise FileNotFoundError(f"Brak pliku: {EXE_PATH}")

    results = {n: {"threads": [], "times": []} for n in INTERVALS_LIST}

    with CSV_PATH.open("w", newline="", encoding="utf-8") as f:
        writer = csv.writer(f, delimiter=";")
        writer.writerow(["Liczba_podzialow", "Liczba_watkow", "Czas_sekundy", "Wyliczone_PI"])

        for n in INTERVALS_LIST:
            for t in THREADS_RANGE:
                proc = subprocess.run(
                    [str(EXE_PATH), str(n), str(t)],
                    capture_output=True,
                    text=True,
                    check=True,
                )
                pi_val, elapsed = parse_output(proc.stdout)
                results[n]["threads"].append(t)
                results[n]["times"].append(elapsed)
                writer.writerow([n, t, f"{elapsed:.6f}", f"{pi_val:.15f}"])
                print(f"N={n} | T={t:2d} | {elapsed:.6f} s", flush=True)

    plt.figure(figsize=(12, 7), dpi=300)
    labels = {
        100_000_000: "100 000 000",
        1_000_000_000: "1 000 000 000",
        3_000_000_000: "3 000 000 000",
    }
    for n in INTERVALS_LIST:
        plt.plot(results[n]["threads"], results[n]["times"], marker="o", markersize=3, label=labels[n])

    plt.title("Czas obliczania PI vs liczba wątków")
    plt.xlabel("Liczba wątków")
    plt.ylabel("Czas [s]")
    plt.grid(True, linestyle="--", alpha=0.6)
    plt.legend()
    plt.tight_layout()
    plt.savefig(PLOT_PATH)
    print("GOTOWE ->", PLOT_PATH)


if __name__ == "__main__":
    main()
