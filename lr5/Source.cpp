#include <iostream>
#include <vector>
#include <random>
#include <chrono>
#include <thread>
#include <mutex>
#include <queue>
#include <condition_variable>
#include <atomic>
#include <cmath>
#include <functional>
#include <climits>
#include <locale.h>

using namespace std;
using namespace std::chrono;

const int ARRAY_SIZE = 100'000'000;
const int MIN_VALUE = 10'000;
const int MAX_VALUE = 100'000;

// Генерация случайного массива
vector<int> generate_random_array(size_t size) {
    random_device rd;
    mt19937 gen(rd());
    uniform_int_distribution<> dist(MIN_VALUE, MAX_VALUE);

    vector<int> array(size);
    for (size_t i = 0; i < size; ++i) {
        array[i] = dist(gen);
    }
    return array;
}

// Проверка на простое число
bool is_prime(int n) {
    if (n <= 1) return false;
    if (n == 2) return true;
    if (n % 2 == 0) return false;

    for (int i = 3; i <= sqrt(n); i += 2) {
        if (n % i == 0) return false;
    }
    return true;
}

// Однопоточный подсчет простых чисел
int count_primes_single_thread(const vector<int>& array) {
    int count = 0;
    for (int num : array) {
        if (is_prime(num)) {
            count++;
        }
    }
    return count;
}

// Многопоточный подсчет простых чисел
int count_primes_multi_thread(const vector<int>& array, int thread_count) {
    vector<thread> threads;
    vector<int> partial_counts(thread_count, 0);

    auto worker = [&](int thread_id) {
        size_t start = thread_id * array.size() / thread_count;
        size_t end = (thread_id + 1) * array.size() / thread_count;

        for (size_t i = start; i < end; ++i) {
            if (is_prime(array[i])) {
                partial_counts[thread_id]++;
            }
        }
        };

    for (int i = 0; i < thread_count; ++i) {
        threads.emplace_back(worker, i);
    }

    for (auto& t : threads) {
        t.join();
    }

    int total = 0;
    for (int cnt : partial_counts) {
        total += cnt;
    }
    return total;
}

// Пул потоков для динамического распределения задач
class ThreadPool {
private:
    vector<thread> workers;
    queue<function<void()>> tasks;
    mutex queue_mutex;
    condition_variable condition;
    bool stop;
    atomic<int> active_tasks;
    condition_variable completion_cv;

public:
    explicit ThreadPool(size_t threads) : stop(false), active_tasks(0) {
        for (size_t i = 0; i < threads; ++i) {
            workers.emplace_back([this] {
                while (true) {
                    function<void()> task;
                    {
                        unique_lock<mutex> lock(this->queue_mutex);
                        this->condition.wait(lock, [this] {
                            return this->stop || !this->tasks.empty();
                            });
                        if (this->stop && this->tasks.empty())
                            return;
                        task = move(this->tasks.front());
                        this->tasks.pop();
                        active_tasks++;
                    }
                    task();
                    {
                        unique_lock<mutex> lock(this->queue_mutex);
                        active_tasks--;
                        if (active_tasks == 0 && tasks.empty()) {
                            completion_cv.notify_one();
                        }
                    }
                }
                });
        }
    }

    template<class F>
    void enqueue(F&& f) {
        {
            unique_lock<mutex> lock(queue_mutex);
            tasks.emplace(forward<F>(f));
        }
        condition.notify_one();
    }

    void wait_completion() {
        unique_lock<mutex> lock(queue_mutex);
        completion_cv.wait(lock, [this] {
            return tasks.empty() && active_tasks == 0;
            });
    }

    ~ThreadPool() {
        {
            unique_lock<mutex> lock(queue_mutex);
            stop = true;
        }
        condition.notify_all();
        for (thread& worker : workers) {
            worker.join();
        }
    }
};

// Многопоточный подсчет с использованием пула потоков
int count_primes_thread_pool(const vector<int>& array, ThreadPool& pool, int block_size) {
    atomic<int> total_count(0);
    mutex cout_mutex;

    for (size_t start = 0; start < array.size(); start += block_size) {
        size_t end = min(start + block_size, array.size());
        pool.enqueue([start, end, &array, &total_count, &cout_mutex] {
            int local_count = 0;
            for (size_t i = start; i < end; ++i) {
                if (is_prime(array[i])) {
                    local_count++;
                }
            }
            total_count += local_count;
            });
    }

    pool.wait_completion();
    return total_count.load();
}

int main() {
    setlocale(LC_ALL, "Russian");

    // 1. Генерация массива
    cout << "Генерация массива из " << ARRAY_SIZE << " случайных чисел..." << endl;
    auto array = generate_random_array(ARRAY_SIZE);
    cout << "Массив успешно сгенерирован." << endl << endl;

    // 2. Однопоточный подсчет
    cout << "Однопоточный подсчет простых чисел..." << endl;
    auto start = high_resolution_clock::now();
    int single_count = count_primes_single_thread(array);
    auto end = high_resolution_clock::now();
    auto single_time = duration_cast<milliseconds>(end - start).count();
    cout << "Найдено простых чисел: " << single_count << endl;
    cout << "Затраченное время: " << single_time << " мс" << endl << endl;

    // 3. Многопоточный подсчет
    cout << "Многопоточный подсчет..." << endl;

    // Эксперимент с разным количеством потоков
    vector<int> thread_counts = { 2, 4, 8, 16, 32, 64, 128 };
    pair<int, long long> best_static(0, LLONG_MAX);

    for (int threads : thread_counts) {
        cout << "Тестирование с " << threads << " потоками..." << endl;
        start = high_resolution_clock::now();
        int multi_count = count_primes_multi_thread(array, threads);
        end = high_resolution_clock::now();
        auto multi_time = duration_cast<milliseconds>(end - start).count();

        cout << "Потоков: " << threads << ", Найдено простых чисел: " << multi_count
            << ", Время: " << multi_time << " мс" << endl;

        if (multi_time < best_static.second) {
            best_static = { threads, multi_time };
        }
    }

    cout << "Лучший результат: " << best_static.first
        << " потока(ов), " << best_static.second << " мс" << endl << endl;

    // 4. Многопоточный подсчет с пулом потоков
    cout << "Многопоточный подсчет с использованием пула потоков..." << endl;

    // Эксперимент с разными размерами блоков и пула потоков
    vector<int> block_sizes = { 10'000, 50'000, 100'000, 500'000, 1'000'000 };
    vector<int> pool_sizes = { 2, 4, 8, 16, 32 };
    tuple<int, int, long long> best_pool(0, 0, LLONG_MAX);

    for (int pool_size : pool_sizes) {
        ThreadPool pool(pool_size);

        for (int block_size : block_sizes) {
            cout << "Тестирование: размер пула = " << pool_size
                << ", размер блока = " << block_size << "..." << endl;

            start = high_resolution_clock::now();
            int pool_count = count_primes_thread_pool(array, pool, block_size);
            end = high_resolution_clock::now();
            auto pool_time = duration_cast<milliseconds>(end - start).count();

            cout << "Пул: " << pool_size << ", Блок: " << block_size
                << ", Найдено простых чисел: " << pool_count << ", Время: " << pool_time << " мс" << endl;

            if (pool_time < get<2>(best_pool)) {
                best_pool = { pool_size, block_size, pool_time };
            }
        }
    }

    cout << "Лучший результат (пул потоков): размер пула = " << get<0>(best_pool)
        << ", размер блока = " << get<1>(best_pool)
        << ", время = " << get<2>(best_pool) << " мс" << endl;

    return 0;
}