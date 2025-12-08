#include "Threadx.hpp"

using namespace std;

// Global print lock so outputs are clean and not mixed
mutex print_lock;

struct PrintJob
{
    int id;
    PrintJob(int v) : id(v) {}

    void operator()() //operator overloading for making this PrintJob a functor - class that acts as a function 
    {
        {
            lock_guard<mutex> guard(print_lock);
            cout << "[Task " << id << "] running on thread"
                 << this_thread::get_id() << "\n";
        }
        this_thread::sleep_for(chrono::milliseconds(200));
    }
};


int main()
{
    cout << "Starting ThreadX tests...\n";

    ThreadPool pool(4, 2); // 4 workers, max 2 heavy tasks at once

    for (int i = 1; i <= 10; i++)
    {
        PrintJob *job = new PrintJob(i);

        function<void()> f = bind(&PrintJob::operator(), job); //job()

        bool heavy = (i % 3 == 0);
        int priority = (i % 5);

        pool.submit(f, priority, heavy);
    }

    this_thread::sleep_for(chrono::seconds(4));

    pool.shutdown();

    cout << "ThreadX tests completed.\n";
    return 0;
}
