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
        //workers.emplace_back(&ThreadPool::worker_loop, this); 
        workers.push_back(thread(&ThreadPool::worker_loop, this));//this->worker_loop()
    }
}

long long ThreadPool::submit(function<void()> work, int priority, bool heavy)
{
    lock_guard<mutex> lock(m);//blocks any other function that tries to lock m
                             //taking ownership of mutex and giving it back at the end of scope 
    long long id = next_id++;
    //queue.emplace_back(work, priority, heavy, id);
    queue.push_back(Task(work, priority, heavy, id));
    cv.notify_one(); // notify one sleeping worker thread that one more tasks have been pushed into queue 
    //if no one is sleeping, nothing happens
    return id;
}

// Aging: older tasks increase priority over time
double ThreadPool::effective_priority(const Task &t)
{
    using namespace chrono;
    //Suppose the task has waited 1 and 3-quarter seconds. It measures the elapsed time, then converts that to seconds as a double. That's 1 point 7 5.
    //It may store that as nanosecond ticks or something else, but the unit isn't guaranteed. The next part converts that to seconds as a double, then takes the plain number 1 point 7 5.
    double age = duration_cast<duration<double>>(steady_clock::now() - t.ts).count();
    //.count converts 3.75 seconds txo 3.75
    //alternative to using namesp chrono//    double age = chrono::duration_cast<chrono::duration<double>>(chrono::steady_clock::now() - t.ts).count();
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
            //Sure. In submit , we just grab the lock, put the task in, and let go. In the worker loop, we need to grab the lock, then go to sleep until there's something to do. Sleeping means we have to let go of the lock so others can use it, and then grab it back when we wake up. That's why it needs a different kind of lock
            cv.wait(lock, [&]
                    { return stopping.load() || !queue.empty(); });
            //stopping.load returns the current value of stopping, if true shutdown had been called,
            // if true the worker continues else it sleeps
            //it sleeps inside wait and won't move forward untill wait releases it
            if (stopping.load() && queue.empty())
                return;

            int idx = select_task_index();
            if (idx == -1)
            {
                cv.wait_for(lock, chrono::milliseconds(50));
                //cv.wait waits untill notify is called, cv.wait_for waits untill 50ms or untill notify is called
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
    if (!stopping.compare_exchange_strong(expected, true))  //if stopping=false, it sets it to true and execute complete function else, just exits the shutdown function 
        return;

    {
        lock_guard<mutex> lock(m);
        cv.notify_all();
    }

    for (size_t i = 0; i < workers.size(); i++)
    {
        if (workers[i].joinable()) //can .join be still be called to the current worker
            workers[i].join(); //pause here until that worker thread finishes
    }

    workers.clear();
}
