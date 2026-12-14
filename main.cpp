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

// Każdy wątek zapisuje do innego elementu wektora.
partial_sums[id] = local_sum;
    };

    try {
        for (unsigned int t = 0; t < num_threads; ++t) {
            workers.emplace_back(thread_task, t);
        }
    }
    catch (...) {
        // Jeśli nie uda się utworzyć kolejnego wątku, czekamy na już uruchomione.
        for (auto& worker : workers) {
            if (worker.joinable()) {
                worker.join();
            }
        }
        throw;
    }

    for (auto& worker : workers) {
        if (worker.joinable()) {
            worker.join();
        }
    }

    double total_sum = 0.0;
    for (double value : partial_sums) {
        total_sum += value;
    }

    return total_sum * step;
}

/**
 * @brief Główna funkcja programu.
 *
 * Obsługuje parametry przekazane z wiersza poleceń (<podzialy> <watki>)
 * lub pobiera je interaktywnie ze standardowego wejścia.
 *
 * @param argc Liczba argumentów wywołania programu.
 * @param argv Tablica ciągów znaków z argumentami wywołania.
 * @return int Status zakończenia programu (0 w przypadku powodzenia).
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
        const double pi_estimate =
            compute_pi_parallel(num_intervals, num_threads);
        const auto end_time = std::chrono::steady_clock::now();

        const std::chrono::duration<double> duration =
            end_time - start_time;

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