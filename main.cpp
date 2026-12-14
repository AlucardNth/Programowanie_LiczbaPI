/**
 * @file main.cpp
 * @brief Wielowątkowe obliczanie przybliżonej wartości liczby PI metodą całkowania numerycznego.
 * @version 1.1
 * @date 2026
 *
 * @details Program oblicza przybliżenie liczby PI za pomocą całki oznaczonej:
 * \f[ \pi = \int_{0}^{1} \frac{4}{1 + x^2} \, dx \f]
 * Wykorzystuje metodę prostokątów (punktu środkowego) oraz zrównoleglenie obliczeń
 * przy pomocy biblioteki standardowej `<thread>` i wyrażeń lambda.
 */

#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

 /**
  * @brief Funkcja podcałkowa f(x) = 4 / (1 + x^2).
  *
  * @param x Punkt z przedziału całkowania [0, 1].
  * @return double Wartość funkcji w punkcie x.
  */
inline double integrand(double x) {
    return 4.0 / (1.0 + x * x);
}

/**
 * @brief Bezpiecznie konwertuje ciąg znaków na liczbę całkowitą bez znaku.
 *
 * Sprawdza, czy tekst nie jest pusty, nie zaczyna się od znaku minus,
 * został w całości sparsowany oraz mieści się w zakresie typu docelowego `T`.
 *
 * @tparam T Docelowy typ całkowity bez znaku (np. unsigned int, unsigned long long).
 * @param text Ciąg znaków do przekonwertowania.
 * @param result Referencja na zmienną, do której zostanie zapisany wynik.
 * @return true Jeśli konwersja zakończyła się powodzeniem.
 * @return false W przypadku błędnego formatu lub przekroczenia zakresu typu.
 */
template <typename T>
bool parse_unsigned(const std::string& text, T& result) {
    if (text.empty() || text[0] == '-') {
        return false;
    }
    try {
        std::size_t pos = 0;
        unsigned long long parsed = std::stoull(text, &pos, 10);
        if (pos != text.size() || parsed > std::numeric_limits<T>::max()) {
            return false;
        }
        result = static_cast<T>(parsed);
        return true;
    }
    catch (...) {
        return false;
    }
}

/**
 * @brief Oblicza przybliżoną wartość liczby PI równolegle na zadanej liczbie wątków.
 *
 * Dzieli przedział [0, 1] na `num_intervals` podprzedziałów, równomiernie rozkłada
 * ewentualną resztę z dzielenia pomiędzy `num_threads` wątków roboczych
 * przy użyciu wyrażenia lambda oraz zabezpiecza tworzenie wątków przed wyjątkami.
 *
 * @param num_intervals Liczba podprzedziałów całkowania.
 * @param num_threads Liczba wątków roboczych.
 * @return double Przybliżona wartość liczby PI.
 */
double compute_pi_parallel(unsigned long long num_intervals, unsigned int num_threads) {
    if (num_threads == 0 || num_intervals == 0) {
        return 0.0;
    }
    if (num_threads > num_intervals) {
        num_threads = static_cast<unsigned int>(num_intervals);
    }

    const double step = 1.0 / static_cast<double>(num_intervals);
    const unsigned long long base_chunk = num_intervals / num_threads;
    const unsigned long long remainder = num_intervals % num_threads;

    std::vector<double> partial_sums(num_threads, 0.0);
    std::vector<std::thread> workers;
    workers.reserve(num_threads);

    // Wyrażenie lambda realizujące obliczenia dla pojedynczego wątku
    auto thread_task = [base_chunk, remainder, step, &partial_sums](unsigned int id) {
        const unsigned long long extra_before_id =
            std::min(static_cast<unsigned long long>(id), remainder);
        const unsigned long long start =
            static_cast<unsigned long long>(id) * base_chunk + extra_before_id;
        const unsigned long long chunk_size =
            base_chunk + (static_cast<unsigned long long>(id) < remainder ? 1ULL : 0ULL);
        const unsigned long long end = start + chunk_size;

        double local_sum = 0.0;
        for (unsigned long long i = start; i < end; ++i) {
            const double x = (static_cast<double>(i) + 0.5) * step;
            local_sum += integrand(x);
        }

        // Zapis do dedykowanego elementu wektora (brak wyścigu danych)
        partial_sums[id] = local_sum;
        };

    // Uruchomienie wątków z obsługą wyjątków
    try {
        for (unsigned int t = 0; t < num_threads; ++t) {
            workers.emplace_back(thread_task, t);
        }
    }
    catch (...) {
        // Jeśli nie uda się utworzyć kolejnego wątku, czekamy na już uruchomione
        for (auto& worker : workers) {
            if (worker.joinable()) {
                worker.join();
            }
        }
        throw;
    }

    // Oczekiwanie na zakończenie wszystkich wątków (join)
    for (auto& worker : workers) {
        if (worker.joinable()) {
            worker.join();
        }
    }

    // Agregacja wyników cząstkowych
    double total_sum = 0.0;
    for (double value : partial_sums) {
        total_sum += value;
    }

    return total_sum * step;
}

/**
 * @brief Główna funkcja programu.
 *
 * Obsługuje parametry przekazane z wiersza poleceń (`<podzialy> <watki>`)
 * lub pobiera je interaktywnie ze standardowego wejścia, gdy nie podano argumentów.
 * Mierzy i wyświetla czas obliczeń (zegar monotoniczny `steady_clock`) oraz wyliczoną wartość PI.
 *
 * @param argc Liczba argumentów wywołania programu.
 * @param argv Tablica ciągów znaków z argumentami wywołania.
 * @return int Status zakończenia programu (0 w przypadku powodzenia, 1 w przypadku błędu).
 */
int main(int argc, char* argv[]) {
    unsigned long long num_intervals = 0;
    unsigned int num_threads = 1;

    if (argc == 3) {
        if (!parse_unsigned(std::string(argv[1]), num_intervals) ||
            !parse_unsigned(std::string(argv[2]), num_threads) ||
            num_intervals == 0 || num_threads == 0) {
            std::cerr << "Blad: podaj dodatnia liczbe podzialow i watkow.\n";
            std::cerr << "Uzycie: " << argv[0] << " <podzialy> <watki>\n";
            return 1;
        }
    }
    else if (argc == 1) {
        std::string intervals_input;
        std::string threads_input;

        std::cout << "Podaj liczbe podzialow calki: ";
        if (!(std::cin >> intervals_input) ||
            !parse_unsigned(intervals_input, num_intervals) ||
            num_intervals == 0) {
            std::cerr << "Blad: liczba podzialow musi byc dodatnia.\n";
            return 1;
        }

        std::cout << "Podaj liczbe watkow: ";
        if (!(std::cin >> threads_input) ||
            !parse_unsigned(threads_input, num_threads) ||
            num_threads == 0) {
            std::cerr << "Blad: liczba watkow musi byc dodatnia.\n";
            return 1;
        }
    }
    else {
        std::cerr << "Nieprawidlowa liczba argumentow.\n";
        std::cerr << "Uzycie: " << argv[0] << " <podzialy> <watki>\n";
        return 1;
    }

    try {
        const auto start_time = std::chrono::steady_clock::now();
        const double pi_estimate = compute_pi_parallel(num_intervals, num_threads);
        const auto end_time = std::chrono::steady_clock::now();

        const std::chrono::duration<double> duration = end_time - start_time;

        std::cout << std::fixed << std::setprecision(15);
        std::cout << "Wyliczone PI: " << pi_estimate << "\n";
        std::cout << std::setprecision(6);
        std::cout << "Czas obliczen: " << duration.count() << " s\n";
    }
    catch (const std::exception& error) {
        std::cerr << "Blad podczas obliczen: " << error.what() << "\n";
        return 1;
    }

    return 0;
}