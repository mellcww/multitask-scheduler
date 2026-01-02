# MultiTask Scheduler: A High-Performance Work-Stealing Thread Pool in C++

This project is a modern, scalable work-stealing thread pool implemented in C++17. It demonstrates advanced concurrency patterns, fine-grained locking, and parallel task scheduling using `std::thread`, `std::mutex`, and `std::atomic`. The scheduler allows efficient execution of a large number of tasks across multiple CPU cores with minimal contention.

## Technical Architecture

### 1. Work-Stealing Scheduler (C++17)
The core scheduler is a native C++ implementation designed for maximum parallelism and minimal synchronization overhead:
- **Per-Thread Queues:** Each worker thread maintains its own task queue with a dedicated mutex. This eliminates global lock contention and allows most tasks to be executed locally.
- **Lock-Free Shutdown & Task Tracking:** Using `std::atomic` variables for shutdown (`done`) and active task tracking (`active_tasks`) ensures that threads can safely coordinate without blocking each other.
- **Task Type Agnostic:** The scheduler uses `std::function<void()>` to represent tasks, allowing lambdas, function pointers, and functors to be submitted seamlessly.
- **Non-Blocking Work Stealing:** Idle threads attempt to steal tasks from other queues using `try_lock()` to avoid waiting, stealing from the back of queues to minimize contention with owners popping from the front.

### 2. Efficient Task Submission
Tasks are distributed across threads using a round-robin strategy:
- **Load Balancing:** Round-robin assignment ensures even distribution of tasks among threads.
- **Front Insertion for Locality:** Tasks are pushed to the front of each thread's queue, optimizing for cache locality and rapid execution.

---

## Production Engineering & Cross-Platform Deployment

### 1. Cross-Architecture Compilation
The scheduler can be built on multiple platforms:
- **Portable C++17 Build:** Tested on Linux, macOS, and Windows.
- **Containerization Ready:** Can be packaged in Docker for reproducible, isolated builds.

### 2. High-Performance Multithreading
- **Thread Pool Size:** Defaults to the number of hardware threads detected via `std::thread::hardware_concurrency()`.
- **Yielding on Idle:** Threads yield to the OS when no work is available, preventing CPU spin-waiting while maintaining responsiveness.
- **Fine-Grained Locks:** Each queue has its own mutex, reducing lock contention under high concurrency.
- 

---

## How To Use

### Build and Run

```bash
# Clone the repository
git clone https://github.com/mellcww/multitask-scheduler.git
cd multitask-scheduler

# Build with g++
g++ -std=c++17 -pthread scheduler.cpp -o scheduler

# Run demo tasks
./scheduler
```

--- 

## Contact

For any inquiries or suggestions, feel free to reach out:

- Email: akiradev02@icloud.com

#
Project Link: [multitask-scheduler](https://github.com/mellcww/multitask-scheduler)
