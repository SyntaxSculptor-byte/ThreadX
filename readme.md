# ThreadX

ThreadX is a C++ thread pool implementation designed to execute tasks concurrently using priority-based scheduling. It uses a fixed pool of worker threads to manage incoming tasks while controlling resource usage and reducing task starvation through priority aging.

## Features

- Configurable number of worker threads.
- Priority-based task scheduling.
- Dynamic priority aging based on task waiting time.
- Configurable limit on concurrent heavy tasks.
- Thread-safe task submission and execution.
- Graceful shutdown and worker thread cleanup.

## How It Works

Tasks are submitted to a shared task queue with a priority value and a flag indicating whether they are computationally heavy.

Worker threads select eligible tasks based on their effective priority, calculated as:

```text
Effective Priority = Base Priority + Waiting Time (seconds)
```

This allows older tasks to gradually gain priority, reducing the chances of starvation.

Mutexes protect shared resources, condition variables allow idle workers to wait for tasks, and atomic variables manage shutdown state and heavy task concurrency.

## Project Structure

```text
ThreadX/
├── Threadx.hpp         # Class and function declarations
├── Threadx.cpp         # Thread pool implementation
├── test_threadx.cpp    # Demonstration of task execution
├── compileCommand.txt  # Compilation instructions
├── .gitignore
└── README.md
```

## Build and Run

Requirements:

- C++11 or later
- GCC compiler with thread support

Compile:

```bash
g++ -std=c++11 Threadx.cpp test_threadx.cpp -pthread -O2 -o threadx
```

Run on Linux:

```bash
./threadx
```

Run on Windows:

```cmd
threadx.exe
```

## Usage

```cpp
#include "Threadx.hpp"

int main() {
    ThreadPool pool(4, 2);

    pool.submit([]() {
        std::cout << "Task executed\n";
    }, 3, false);

    pool.shutdown();
    return 0;
}
```

The thread pool is initialized with four worker threads and allows a maximum of two heavy tasks to execute concurrently.

## Technical Concepts

- C++ multithreading
- Mutexes and condition variables
- Atomic operations
- Priority scheduling and aging
- Thread synchronization
- Resource management

## Future Improvements

- Dynamic worker pool resizing.
- Task cancellation and result retrieval.
- Improved task selection efficiency.
- Exception reporting and performance benchmarking.
