#include <iostream>
#include <vector>
#include <thread>
#include <deque>
#include <mutex>
#include <condition_variable>
#include <functional>
#include <atomic>
#include <future>
#include <random>

// Using a specialized functional type for tasks
using Task = std::function<void()>;

class WorkStealingScheduler {
private:
    // Each worker has its own distinct queue
    struct WorkerQueue {
        std::deque<Task> q;
        std::mutex mtx; // Lock per queue, NOT a global lock
    };

    std::vector<std::unique_ptr<WorkerQueue>> queues;
    std::vector<std::thread> threads;
    std::atomic<bool> done{false}; // Lock-free flag for shutdown
    std::atomic<unsigned> active_tasks{0}; // Track active work

    unsigned thread_count;

    // Helper to get a random index for stealing (Work-stealing algorithm)
    unsigned get_random_victim(unsigned me) {
        static thread_local std::mt19937 rng(std::random_device{}());
        std::uniform_int_distribution<unsigned> dist(0, thread_count - 1);
        unsigned victim = dist(rng);
        return (victim == me) ? (victim + 1) % thread_count : victim;
    }

    void worker_thread(unsigned my_index) {
        while (!done) {
            Task task;
            bool found = false;

            // Try to pop from own queue
            {
                std::unique_lock<std::mutex> lock(queues[my_index]->mtx);
                if (!queues[my_index]->q.empty()) {
                    task = std::move(queues[my_index]->q.front());
                    queues[my_index]->q.pop_front();
                    found = true;
                }
            }

            // If empty, try to steal
            if (!found) {
                for (int i = 0; i < thread_count; ++i) {
                    if (i == my_index) continue; // Don't steal from self
                    
                    unsigned victim = (my_index + i) % thread_count; // Round robin steal attempt
                    
                    if (queues[victim]->mtx.try_lock()) { // Try lock to avoid waiting
                        std::lock_guard<std::mutex> lock(queues[victim]->mtx, std::adopt_lock);
                        if (!queues[victim]->q.empty()) {
                            // Steal from the back
                            task = std::move(queues[victim]->q.back());
                            queues[victim]->q.pop_back();
                            found = true;
                        }
                    }
                    if (found) break;
                }
            }

            // Execute or Yield
            if (found) {
                task();
                active_tasks--;
            } else {
                std::this_thread::yield();
            }
        }
    }

public:
    WorkStealingScheduler(unsigned threads_n = std::thread::hardware_concurrency()) 
        : thread_count(threads_n) {
        
        for (unsigned i = 0; i < thread_count; ++i) {
            queues.push_back(std::make_unique<WorkerQueue>());
        }
        for (unsigned i = 0; i < thread_count; ++i) {
            threads.emplace_back(&WorkStealingScheduler::worker_thread, this, i);
        }
    }

    ~WorkStealingScheduler() {
        done = true;
        for (auto& t : threads) {
            if (t.joinable()) t.join();
        }
    }

    // Submit a task to a random queue (or round-robin) to distribute load initially
    template<typename F>
    void submit(F&& f) {
        active_tasks++;
        static std::atomic<unsigned> index{0};
        unsigned i = index++ % thread_count; // Round-robin submission
        
        {
            std::lock_guard<std::mutex> lock(queues[i]->mtx);
            queues[i]->q.emplace_front(std::forward<F>(f));
        }
    }
};

// DEMO
int main() {
    WorkStealingScheduler pool;

    std::cout << "Submitting 100 tasks..." << std::endl;

    for (int i = 0; i < 100; ++i) {
        pool.submit([i] {
            // Simulate work
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
            // printf is thread-safe, cout is not atomic without syncing
            printf("Task %d executed by thread %lu\n", i, std::hash<std::thread::id>{}(std::this_thread::get_id()));
        });
    }

    std::this_thread::sleep_for(std::chrono::seconds(2)); // Let them finish
    std::cout << "Done." << std::endl;
    return 0;
}