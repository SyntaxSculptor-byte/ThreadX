//desribing, defining and implementing all the functions that were declared in header files.

#include "Threadx.hpp" //include header file 

using namespace std;

// ------------------------ Task Implementation ------------------------

Task::Task() {}

Task::Task(function<void()> w, int p, bool h, long long i)
    : work(w), base_priority(p), heavy(h), id(i)
{
    ts = chrono::steady_clock::now();
}

// ------------------------ ThreadPool Implementation ------------------------

ThreadPool::ThreadPool(int w, int max_heavy)
    : stopping(false), next_id(1),
      max_conc_heavy(max_heavy), heavy_running(0)
{
    if (w <= 0)
        w = 1;
    add_workers(w);
}

ThreadPool::~ThreadPool()
{
    shutdown();
}

void ThreadPool::add_workers(int count)
{
    for (int i = 0; i < count; i++)
    {
        workers.emplace_back(&ThreadPool::worker_loop, this); //this->worker_loop()
    }
}

long long ThreadPool::submit(function<void()> work, int priority, bool heavy)
{
    lock_guard<mutex> lock(m); //taking ownership of mutex and giving it back at the end of scope 
    long long id = next_id++;
    queue.emplace_back(work, priority, heavy, id);
    cv.notify_one(); // notify one sleeping worker thread that one more tasks have been pushed into queue 
    return id;
}

// Aging: older tasks increase priority over time
double ThreadPool::effective_priority(const Task &t)
{
    using namespace chrono;
    double age = duration_cast<duration<double>>(steady_clock::now() - t.ts).count();
    return t.base_priority + age;
}

// Choose highest effective priority task, respecting heavy limit
int ThreadPool::select_task_index()
{
    if (queue.empty())
        return -1;

    int best = -1;
    double bestScore = -1e18;

    for (size_t i = 0; i < queue.size(); i++)
    {
        const Task &t = queue[i];

        if (t.heavy && heavy_running.load() >= max_conc_heavy)
            continue;

        double score = effective_priority(t);
        if (score > bestScore)
        {
            bestScore = score;
            best = (int)i;
        }
    }
    return best;
}

//task that keeps on running in the worker thread till the whole program is closed (shutdown)
void ThreadPool::worker_loop()
{
    while (true)
    {
        Task task;

        {
            unique_lock<mutex> lock(m);
            cv.wait(lock, [&]
                    { return stopping.load() || !queue.empty(); });

            if (stopping.load() && queue.empty())
                return;

            int idx = select_task_index();
            if (idx == -1)
            {
                cv.wait_for(lock, chrono::milliseconds(50));
                continue;
            }

            task = queue[idx];
            queue.erase(queue.begin() + idx);

            if (task.heavy)
                heavy_running.fetch_add(1);
        }

        try
        {
            task.work();
        }
        catch (...)
        {

        }

        if (task.heavy)
            heavy_running.fetch_sub(1);

        cv.notify_one();
    }
}

void ThreadPool :: shutdown()
{
    bool expected = false;
    if (!stopping.compare_exchange_strong(expected, true))
        return;

    {
        lock_guard<mutex> lock(m);
        cv.notify_all();
    }

    for (size_t i = 0; i < workers.size(); i++)
    {
        if (workers[i].joinable())
            workers[i].join();
    }

    workers.clear();
}
