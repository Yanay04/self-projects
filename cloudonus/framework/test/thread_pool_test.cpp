//**********************************************
// Written by: Yanay Shem Tov
//
//**********************************************

#include <atomic>              // std::atomic
#include <chrono>              // std::chrono
#include <condition_variable>  // std::condition_variable
#include <functional>          // std::function
#include <iostream>            // std::cerr, std::cout
#include <memory>              // std::shared_ptr, std::make_shared
#include <mutex>               // std::mutex, std::scoped_lock, std::unique_lock
#include <set>                 // std::set
#include <string>              // std::string
#include <thread>              // std::thread, std::this_thread
#include <vector>              // std::vector

#include "i_cpf_task.hpp" // ICPFTask
#include "thread_pool.hpp" // ThreadPool

using namespace cloudonus;

static int g_failures = 0;

static bool SameCompare(std::shared_ptr<ITask> task1, std::shared_ptr<ITask> task2);
static void TestStopWaitsForRunningTask();
static void TestStopsSkipsQueuedTasks();
static void TestPauseWaitsForRunningTask();
static void TestTaskAddedWhilePausedRunsOnlyAfterContinue();
static void TestRapidPauseContinueCycles();
static void TestReSizeChangesWorkerCount();
static void TestReSizeOnPausedPool();
static void TestConstructorStartsAllWorkers();
static void TestConstructorPaused();

static void Check(bool condition, const char* name)
{
    if (!condition)
    {
        std::cerr << "FAIL: " << name << std::endl;
        ++g_failures;
    }
}

// Polls until condition() is true, or gives up after 2 seconds
static bool WaitUntil(const std::function<bool()>& condition)
{
    for (int i = 0; i < 2000; ++i)
    {
        if (condition())
        {
            return true;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }

    return condition();
}

static bool SameCompare(std::shared_ptr<ITask>, std::shared_ptr<ITask>)
{
    return false;
}

class CountTask : public ICPFTask
{
public:
    explicit CountTask(std::atomic<int>& counter_)
        : m_counter(counter_) 
        {}

private:
    void Execute() override { ++ m_counter; }
    
    std::atomic<int>& m_counter;
};



static void TestAdd()
{
    std::atomic<int> counter(0);
    ThreadPool pool(4, SameCompare);

    for (int i = 0; i < 10; ++i) 
    {
        pool.Add(std::make_shared<CountTask>(counter));
    }
    Check(WaitUntil([&counter] {return 10 == counter;})
    , " 10 added tasks were excuted");
}

class Event
{
public:
    void Set()
    {
        {
            std::scoped_lock<std::mutex> lock(m_mtx);
            m_isSet = true;
        }
        m_cv.notify_all();
    }

    void Wait()
    {
        std::unique_lock<std::mutex> lock(m_mtx);
        m_cv.wait(lock, [this] { return m_isSet; });
    }

private:
    std::mutex m_mtx;
    std::condition_variable m_cv;
    bool m_isSet = false;
};

class EventLog
{
public:
    void Add(const std::string& event_)
    {
        std::scoped_lock<std::mutex> lock(m_mtx);
        m_events.push_back(event_);
    }

    std::vector<std::string> Get()
    {
        std::scoped_lock<std::mutex> lock(m_mtx);
        return m_events;
    }

private:
    std::mutex m_mtx;
    std::vector<std::string> m_events;
};

class BlockTask : public ICPFTask
{
public:
    BlockTask(Event& started_, Event& release_, EventLog& log_)
        : m_started(started_), m_release(release_), m_log(log_) {}

private:
    void Execute() override
    {
        m_started.Set();
        m_release.Wait();
        m_log.Add("task done");
    }

    Event& m_started;
    Event& m_release;
    EventLog& m_log;
};

// Writes "task ran" to the log and tells the test that it ran
class LogTask : public ICPFTask
{
public:
    LogTask(EventLog& log_, Event& ran_) : m_log(log_), m_ran(ran_) {}

private:
    void Execute() override
    {
        m_log.Add("task ran");
        m_ran.Set();
    }

    EventLog& m_log;
    Event& m_ran;
};

// Counts itself as started, then stays busy until the test releases it
class GateTask : public ICPFTask
{
public:
    GateTask(std::atomic<int>& started_, Event& release_)
        : m_started(started_), m_release(release_) {}

private:
    void Execute() override
    {
        ++m_started;
        m_release.Wait();
    }

    std::atomic<int>& m_started;
    Event& m_release;
};

// Collects the id of every thread that ran an IdTask
class IdLog
{
public:
    void Add(std::thread::id id_)
    {
        std::scoped_lock<std::mutex> lock(m_mtx);
        m_ids.push_back(id_);
    }

    std::size_t Count()
    {
        std::scoped_lock<std::mutex> lock(m_mtx);
        return m_ids.size();
    }

    std::size_t DistinctCount()
    {
        std::scoped_lock<std::mutex> lock(m_mtx);
        return std::set<std::thread::id>(m_ids.begin(), m_ids.end()).size();
    }

private:
    std::mutex m_mtx;
    std::vector<std::thread::id> m_ids;
};

// Records which thread ran it; the short sleep makes several workers overlap
class IdTask : public ICPFTask
{
public:
    explicit IdTask(IdLog& log_) : m_log(log_) {}

private:
    void Execute() override
    {
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
        m_log.Add(std::this_thread::get_id());
    }

    IdLog& m_log;
};

static void TestStopWaitsForRunningTask()
{
    EventLog log;
    Event started;
    Event release;
    Event stopCalled;
    ThreadPool pool(1, SameCompare);

    pool.Add(std::make_shared<BlockTask>(started, release, log));
    started.Wait();
    std::thread stopper([&pool, &log, &stopCalled]
    {
        stopCalled.Set();
        pool.Stop();
        log.Add("stop returned");
    });

    stopCalled.Wait();
    release.Set();
    stopper.join();

    const std::vector<std::string> expected = {"task done", "stop returned"};
    Check(expected == log.Get(), "Stop returns only after the running task is done");
}

static void TestStopsSkipsQueuedTasks()
{
    std::atomic<int> counter(0);
    ThreadPool pool(2, SameCompare);

    pool.Pause();

    for (int i = 0; i < 5; ++i) 
    {
        pool.Add(std::make_shared<CountTask>(counter));
    }
    pool.Stop();

    Check(0 == counter, "queued tasks not executed after stop");
}

static void TestPauseWaitsForRunningTask()
{
    EventLog log;
    Event started;
    Event release;
    Event pauseCalled;
    ThreadPool pool(1, SameCompare);

    pool.Add(std::make_shared<BlockTask>(started, release, log));
    started.Wait();                 // the worker is inside the task

    std::thread pauser([&pool, &log, &pauseCalled]
    {
        pauseCalled.Set();          // "I am about to call Pause"
        pool.Pause();
        log.Add("pause returned");
    });

    pauseCalled.Wait();
    release.Set();                  // now let the task finish
    pauser.join();

    const std::vector<std::string> expected = {"task done", "pause returned"};
    Check(expected == log.Get(), "Pause returns only after the running task is done");
}

static void TestTaskAddedWhilePausedRunsOnlyAfterContinue()
{
    EventLog log;
    Event ran;
    ThreadPool pool(2, SameCompare);

    pool.Pause();                   // returns when both workers are asleep
    pool.Add(std::make_shared<LogTask>(log, ran));
    log.Add("before continue");

    pool.Continue();
    ran.Wait();                     // the task can only run now

    const std::vector<std::string> expected = {"before continue", "task ran"};
    Check(expected == log.Get(), "a task added while paused runs only after Continue");
}

static void TestRapidPauseContinueCycles()
{
    const int tasks = 2000;
    std::vector<std::atomic<int>> runs(tasks);      // runs[i] = how many times task i ran
    ThreadPool pool(4, SameCompare);

    std::thread producer([&pool, &runs]
    {
        for (int i = 0; i < tasks; ++i)
        {
            pool.Add(std::make_shared<CountTask>(runs[i]));
        }
    });

    for (int i = 0; i < 200; ++i)
    {
        pool.Pause();
        pool.Pause();               // Pause on a paused pool
        pool.Continue();
        pool.Continue();            // Continue on a running pool
    }

    producer.join();

    Check(WaitUntil([&runs]
    {
        int done = 0;
        for (const std::atomic<int>& r : runs)
        {
            done += r;
        }
        return tasks == done;
    }), "all tasks ran");

    bool exactlyOnce = true;
    for (const std::atomic<int>& r : runs)
    {
        if (1 != r)
        {
            exactlyOnce = false;
        }
    }
    Check(exactlyOnce, "every task ran exactly once");
}

static void TestReSizeChangesWorkerCount()
{
    std::atomic<int> started(0);
    Event release;
    IdLog ids;
    ThreadPool pool(1, SameCompare);

    // grow 1 -> 4: four blocked tasks can be running together only with 4 workers
    pool.ReSize(4);
    for (int i = 0; i < 4; ++i)
    {
        pool.Add(std::make_shared<GateTask>(started, release));
    }
    Check(WaitUntil([&started] { return 4 == started; }),
          "after ReSize(4), four tasks run at the same time");
    release.Set();

    // shrink 4 -> 2: ReSize returns only after the two extra workers are gone
    pool.ReSize(2);
    for (int i = 0; i < 100; ++i)
    {
        pool.Add(std::make_shared<IdTask>(ids));
    }
    Check(WaitUntil([&ids] { return 100 == ids.Count(); }),
          "all tasks ran after ReSize(2)");
    Check(ids.DistinctCount() <= 2, "after ReSize(2), tasks run on at most 2 threads");
}

static void TestReSizeOnPausedPool()
{
    EventLog log;
    Event ran;
    ThreadPool pool(4, SameCompare);

    pool.Pause();
    pool.ReSize(2);                 // shrink while paused: must not hang
    pool.ReSize(5);                 // grow while paused: the new workers must stay paused

    for (int i = 0; i < 20; ++i)
    {
        pool.Add(std::make_shared<LogTask>(log, ran));
    }
    log.Add("before continue");

    pool.Continue();
    ran.Wait();                     // tasks can only run now

    Check("before continue" == log.Get().front(),
          "after ReSize on a paused pool, tasks still wait for Continue");
}

static void TestConstructorStartsAllWorkers()
{
    std::atomic<int> started(0);
    Event release;
    ThreadPool pool(4, SameCompare);

    // four blocked tasks can be running together only if the pool has 4 workers
    for (int i = 0; i < 4; ++i)
    {
        pool.Add(std::make_shared<GateTask>(started, release));
    }

    Check(WaitUntil([&started] { return 4 == started; }),
          "a pool of 4 runs four tasks at the same time");
    release.Set();
}

static void TestConstructorPaused()
{
    EventLog log;
    Event ran;
    ThreadPool pool(2, SameCompare, true);      // starts paused

    for (int i = 0; i < 20; ++i)
    {
        pool.Add(std::make_shared<LogTask>(log, ran));
    }
    log.Add("before continue");

    pool.Continue();
    ran.Wait();                     // tasks can only run now

    Check("before continue" == log.Get().front(),
          "a pool created paused runs tasks only after Continue");
}

int main()
{
    Singleton<Logger>::GetInstance()->SetLevel(Logger::Level::DEBUG);

    TestAdd();
    TestStopWaitsForRunningTask();
    TestStopsSkipsQueuedTasks();
    TestPauseWaitsForRunningTask();
    TestTaskAddedWhilePausedRunsOnlyAfterContinue();
    TestRapidPauseContinueCycles();
    TestReSizeChangesWorkerCount();
    TestReSizeOnPausedPool();
    TestConstructorStartsAllWorkers();
    TestConstructorPaused();

    if (0 != g_failures) 
    {
        std::cerr << g_failures << " tests failed" << std::endl;
        return 1;
    }
    std::cout << "all tests passed" << std::endl;
    return 0;
}
