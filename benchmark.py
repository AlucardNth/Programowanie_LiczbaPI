import csv
import os
import re
import subprocess
from pathlib import Path

import matplotlib.pyplot as plt


# ================= KONFIGURACJA =================
# Ścieżka do pliku wykonywalnego skompilowanego z poprawionego main.cpp.
# Dostosuj ją do nazwy projektu i konfiguracji kompilacji.
EXE_PATH = Path(r"x64\Release\Program.exe")

INTERVALS_LIST = [
    100_000_000,
    1_000_000_000,
    3_000_000_000,
]

THREADS_RANGE = range(1, 51)  # Testowane liczby wątków: 1–50

CSV_FILENAME = Path("wyniki_pi.csv")
PLOT_FILENAME = Path("wykres_wydajnosci.png")
PROCESS_TIMEOUT_SECONDS = None  # Np. 3600, aby ustawić limit jednej próby.
# ================================================


# Obsługuje zwykłe liczby dziesiętne oraz zapis naukowy.
NUMBER_PATTERN = r"[+-]?(?:\d+(?:\.\d*)?|\.\d+)(?:[eE][+-]?\d+)?"


def parse_output(stdout_text: str):
    """Odczytuje PI i czas z komunikatów poprawionego programu C++."""
    pi_match = re.search(
        rf"Wyliczone\s+PI:\s*({NUMBER_PATTERN})",
        stdout_text,
        re.IGNORECASE,
    )
    time_match = re.search(
        rf"Czas\s+obliczen:\s*({NUMBER_PATTERN})\s*s",
        stdout_text,
        re.IGNORECASE,
    )

    if not pi_match or not time_match:
        raise ValueError(
            "Nie udało się odczytać wyników z wyjścia programu C++.\n"
            f"Otrzymane wyjście:\n{stdout_text}"
        )

    pi_val = float(pi_match.group(1))
    time_val = float(time_match.group(1))

    if time_val < 0:
        raise ValueError(f"Program zwrócił nieprawidłowy czas: {time_val}")

    return pi_val, time_val


def run_single_benchmark(intervals: int, threads: int):
    """Uruchamia jedną próbę programu C++ i zwraca PI oraz czas obliczeń."""
    command = [str(EXE_PATH), str(intervals), str(threads)]

    try:
        completed = subprocess.run(
            command,
            capture_output=True,
            text=True,
            encoding="utf-8",
            errors="replace",
            check=False,
            timeout=PROCESS_TIMEOUT_SECONDS,
        )
    except subprocess.TimeoutExpired as error:
        raise RuntimeError(
            f"Przekroczono limit czasu dla N={intervals}, wątki={threads}."
        ) from error
    except OSError as error:
        raise RuntimeError(
            f"Nie udało się uruchomić programu: {EXE_PATH}\n{error}"
        ) from error

    if completed.returncode != 0:
        raise RuntimeError(
            f"Program zakończył się kodem {completed.returncode}.\n"
            f"Parametry: N={intervals}, wątki={threads}\n"
            f"stderr:\n{completed.stderr}\n"
            f"stdout:\n{completed.stdout}"
        )

    return parse_output(completed.stdout)


def run_benchmarks():
    """Wykonuje wszystkie konfiguracje i zapisuje wyniki do pliku CSV."""