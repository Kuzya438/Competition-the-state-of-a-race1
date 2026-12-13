#include <atomic>
#include <chrono>
#include <cstdlib>
#include <iostream>
#include <thread>

struct Parameters {
    std::atomic<int> clients{ 0 };
    int max_clients{ 10 };
};

void client_thread(Parameters& p) {
    for (int i{}; i < p.max_clients; ++i) {
        std::this_thread::sleep_for(std::chrono::seconds(1));
        int new_value = p.clients.fetch_add(1, std::memory_order_relaxed) + 1;
        std::cout << "[Клиент]   Пришёл клиент. В очереди: " << new_value << std::endl;
    }
    std::cout << "[Клиент]   Все клиенты пришли." << std::endl;
}

void operator_thread(Parameters& p) {
    while (true) {
        std::this_thread::sleep_for(std::chrono::seconds(2));
        int expected = p.clients.load(std::memory_order_relaxed);
        bool served = false;

        while (expected > 0) {
            if (p.clients.compare_exchange_weak(expected, expected - 1, std::memory_order_relaxed, std::memory_order_relaxed)) {
                served = true;
                break;
            }
        }

        if (served) {
            std::cout << "[Оператор]   Обслужен клиент. В очереди: " << expected - 1 << std::endl;
        }
        else {
            std::cout << "[Оператор]   Очередь пуста, новых клиентов нет. Работа завершена." << std::endl;
            break;
        }
    }
}

int main() {
    setlocale(LC_ALL, "RU");

    Parameters p;
    std::cout << "Максимальное число клиентов: " << p.max_clients << std::endl << std::endl;

    auto start = std::chrono::steady_clock::now();

    std::thread t1(client_thread, std::ref(p));
    std::thread t2(operator_thread, std::ref(p));
    t1.join();
    t2.join();

    auto end = std::chrono::steady_clock::now();
    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count();
    std::cout << "Программа завершена. Время работы: " << ms / 1000.0 << " c." << std::endl;

    return EXIT_SUCCESS;
}