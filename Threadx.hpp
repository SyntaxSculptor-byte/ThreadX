#ifndef THREADX_HPP
#define THREADX_HPP

#include <iostream>
#include <thread>
#include <vector>
#include <mutex>
#include <condition_variable>
#include <functional>
#include <chrono>
#include <deque>
#include <atomic>

using namespace std;

// Represents a task with priority and optional heavy-flag
struct Task
{
    function<void()> work;
    int base_priority;
    bool heavy;
    chrono::steady_clock::time_point ts;
    long long id;

    Task();                                               // default constructor
    Task(function<void()> w, int p, bool h, long long i); // paremeterized constructor
};

// Thread pool with priority-based scheduling, aging, and heavy-task limiting
class ThreadPool
{
private:
    vector<thread> workers; //storing threads 
    deque<Task> queue; //storing tasks
    mutex m; // mutual exclusivity while accessing queue 
    condition_variable cv; // make a thread sleep or wake up in one call (cv.notify_one /notify_all)

    atomic<bool> stopping;
    atomic<long long> next_id;

    int max_conc_heavy;
    atomic<int> heavy_running;

private:
    void worker_loop(); // Worker thread function
    double effective_priority(const Task &t);
    int select_task_index(); // Chooses best task index

public:
    ThreadPool(int workers = 4, int max_heavy = 2);
    ~ThreadPool();

    void add_workers(int count);
    long long submit(function<void()> work, int priority = 0, bool heavy = false);
    void shutdown();
};

#endif
