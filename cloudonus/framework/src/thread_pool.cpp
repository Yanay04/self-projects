//  ***********************************************
//  * Written by: Yanay Shem Tov
//  ***********************************************

#include <algorithm>  // std::find_if
#include <cstddef>    // std::size_t
#include <cxxabi.h>   // abi::__forced_unwind
#include <memory>     // std::make_shared, std::shared_ptr
#include <mutex>      // std::scoped_lock, std::unique_lock
#include <pthread.h>  // pthread_cancel
#include <thread>     // std::thread, std::this_thread
#include <vector>     // std::vector

#include "thread_pool.hpp" // ThreadPool API
#include "logger.hpp"      // FunctionLog class for debug reasons

namespace cloudonus
{

thread_local bool t_shouldExit = false;

// ========== Pause Task ========== //
class ThreadPool::PauseTask : public ITask
{
public:
    explicit PauseTask(ThreadPool& pool_);

private:
    void Execute() override;

    ThreadPool& m_pool;
};

// ========== Exit Task ========== //
class ThreadPool::ExitTask : public ITask
{
public:
    explicit ExitTask(ThreadPool& pool_);

private:
    void Execute() override;

    ThreadPool& m_pool;
};

ThreadPool::ThreadPool(std::size_t numberOfWorkers_,CompareFunc compareFunction_, bool isPaused_)
                    : m_ExitTaskpill(std::make_shared<ExitTask>(*this)),
                    m_pq(compareFunction_ ? compareFunction_
                      : [](std::shared_ptr<ITask> lhs_, std::shared_ptr<ITask> rhs_)
                        {
                            return *lhs_ < *rhs_;
                        })
                        , m_isStopped(false),
                    m_isPaused(isPaused_),  m_pausedWorkers(0), m_shrinkCount(0)
                    , m_logger(*Singleton<Logger>::GetInstance())
{
    try
    {
        ResizeExpand(numberOfWorkers_);
    }
    catch (const std::exception& e)
    {
        m_logger.Log(std::string("ThreadPool ctor failed: ") + e.what(),
                     Logger::Level::ERROR, true, __FILE__, __LINE__);

        Stop();
        throw;
    }
}

ThreadPool::~ThreadPool() noexcept
{
    try
    {
        Stop();
    }
    catch (const std::bad_alloc&)
    {
        m_logger.Log("ThreadPool dtor: out of memory from push", Logger::Level::ERROR,
                     true, __FILE__, __LINE__);
    }
    catch (const std::system_error& e)
    {
        m_logger.Log(std::string("ThreadPool dtor: system error: ") + e.what(),
                     Logger::Level::ERROR, true, __FILE__, __LINE__);
    }
    catch (const std::exception& e)
    {
        m_logger.Log(std::string("ThreadPool dtor: ") + e.what(),
                     Logger::Level::ERROR, true, __FILE__, __LINE__);
    }
}

void ThreadPool::Pause()
{
    FunctionLog Log("ThreadPool::Pause");

    if (m_isPaused.load() || m_isStopped.load())
    {
        return;
    }

    const std::size_t numberOfWorkers = m_threads.size();

    {
        std::scoped_lock<std::mutex> lock(m_pauseMtx);
        m_isPaused.store(true);
    }

    for (std::size_t i = 0; i < numberOfWorkers; ++i)
    {
        m_pq.Push(std::make_shared<PauseTask>(*this));
    }

    std::unique_lock<std::mutex> waitLock(m_pauseMtx);
    m_pauseCV.wait(waitLock, [this, numberOfWorkers] { return numberOfWorkers == m_pausedWorkers; });

    m_logger.Log("ThreadPool paused", Logger::Level::INFO, false, __FILE__, __LINE__);
}

void ThreadPool::Continue() noexcept
{
    FunctionLog Log("ThreadPool::Continue");

    {
        std::scoped_lock<std::mutex> lock(m_pauseMtx);
        m_isPaused.store(false);
    }
    m_pauseCV.notify_all();

    m_logger.Log("ThreadPool resumed", Logger::Level::INFO, false, __FILE__, __LINE__);
}

void ThreadPool::Stop()
{
    FunctionLog Log("ThreadPool::Stop");

    m_logger.Log("ThreadPool stopping, workers: " + std::to_string(m_threads.size()),
                Logger::Level::INFO, false, __FILE__, __LINE__);

    m_isStopped.store(true);

    for (std::size_t i = 0; i < m_threads.size(); ++i)
    {
        m_pq.Push(m_ExitTaskpill);
    }

    if (m_isPaused.load())
    {
        {
            std::scoped_lock<std::mutex> pauselock(m_pauseMtx);

            m_isPaused.store(false);
        }
        m_pauseCV.notify_all();
    }

    for (std::thread& t : m_threads)
    {
        if (t.joinable())
        {
            try 
            {
                t.join();
            }
            catch (const std::system_error& e)
            {
                m_logger.Log(std::string("ThreadPool::Stop: join failed: ") + e.what(),
                            Logger::Level::ERROR, true, __FILE__, __LINE__);
            }
        }
    }
    m_threads.clear();
}

void ThreadPool::ReSize(std::size_t newSize_)
{
    FunctionLog Log("ThreadPool::ReSize");

    if (m_isStopped.load())
    {
        return;
    }

    const std::size_t currentSize = m_threads.size();

    if (newSize_ > currentSize)
    {
        ResizeExpand(newSize_ - currentSize);
    }
    else if (newSize_ < currentSize)
    {
        ResizeShrink(currentSize - newSize_);
    }
}

void ThreadPool::Add(std::shared_ptr<ITask> taskToAdd_)
{
    FunctionLog Log("ThreadPool::Add");

    m_pq.Push(taskToAdd_);
}

#ifndef NDEBUG
// ForceStop may cancel a worker at any instruction
void ThreadPool::ForceStop()
{
    FunctionLog Log("ThreadPool::ForceStop");

    m_isStopped.store(true);

    for (auto& t : m_threads)
    {
        const int res = pthread_cancel(t.native_handle());
        if (0 != res)
        {
            m_logger.Log("ThreadPool::ForceStop: pthread_cancel failed, error code: "
                     + std::to_string(res),Logger::Level::ERROR, true, __FILE__, __LINE__);
        }
    }

    for (auto& t : m_threads)
    {
        t.join();
    }

    m_threads.clear();
}
#endif

// ========== Private Helpers ========== //
void ThreadPool::ResizeShrink(std::size_t sizeToShrink_)
{
    FunctionLog log("ThreadPool::ResizeShrink");

    {
        std::unique_lock<std::mutex> lock(m_pauseMtx);
        m_exited.clear();

        if (m_isPaused.load())
        {
            m_shrinkCount = sizeToShrink_;
            m_pauseCV.notify_all();
        }
        else
        {
            for (std::size_t i = 0; i < sizeToShrink_; ++i)
            {
                m_pq.Push(std::make_shared<ExitTask>(*this));
            }
        }

        m_pauseCV.wait(lock, [this, sizeToShrink_]
                       { return m_exited.size() == sizeToShrink_; });
    }

    for (const std::thread::id& id : m_exited)
    {
        auto it = std::find_if(m_threads.begin(), m_threads.end(),
                        [id](const std::thread& t_) { return t_.get_id() == id; });

        it->join();
        m_threads.erase(it);
    }

    m_exited.clear();
}

void ThreadPool::ResizeExpand(std::size_t sizeToAdd_)
{
    FunctionLog log("ThreadPool::ResizeExpand");
    if (m_isPaused.load())
    {
        for (std::size_t i = 0; i < sizeToAdd_; ++i)
        {
            m_pq.Push(std::make_shared<PauseTask>(*this));
        }
    }

    for (std::size_t i = 0; i < sizeToAdd_; ++i)
    {
        m_threads.emplace_back([this] {WorkerFunc();});
    }

     if (m_isPaused.load())
    {
        std::unique_lock<std::mutex> lock(m_pauseMtx);
        m_pauseCV.wait(lock, [this] { return m_threads.size() == m_pausedWorkers; });
    }
}

void ThreadPool::WorkerFunc()
{
    FunctionLog log("ThreadPool::WorkerFunc");

#ifndef NDEBUG
    // Lets ForceStop cancel this worker at any instruction
    pthread_setcanceltype(PTHREAD_CANCEL_ASYNCHRONOUS, nullptr);
#endif
    while (true)
    {
        std::shared_ptr<ITask> task = m_pq.Pop();

        if (m_isStopped.load())     // Stop was called: queued tasks are not executed
        {
            break;
        }

        try
        {
            task->Execute();

        }
        catch (const abi::__forced_unwind&)
        {
            throw;  // pthread_cancel (ForceStop): must propagate or the thread aborts
        }
        catch (const std::exception& e)
        {
            m_logger.Log(std::string("WorkerFunc: task threw: ") + e.what(),
                        Logger::Level::ERROR, true, __FILE__, __LINE__);
        }

        if (true == t_shouldExit)
        {
            break;
        }
    }
}

// ========== Task Classes Implementation ========== //
ThreadPool::PauseTask::PauseTask(ThreadPool& pool_) : ITask(Priority::ADMIN), m_pool(pool_)
{
    FunctionLog log("ThreadPool::PauseTask:: Ctor");
}

void ThreadPool::PauseTask::Execute()
{
    FunctionLog log("ThreadPool::PauseTask:: Execute");
    std::unique_lock<std::mutex> lock(m_pool.m_pauseMtx);

    ++m_pool.m_pausedWorkers;
    m_pool.m_pauseCV.notify_all();

    m_pool.m_pauseCV.wait(lock, [this] { return false == m_pool.m_isPaused.load()
                                        || m_pool.m_shrinkCount > 0; });

    --m_pool.m_pausedWorkers;
    m_pool.m_pauseCV.notify_all();

    if (m_pool.m_shrinkCount > 0)
    {
        --m_pool.m_shrinkCount;
        m_pool.m_exited.push_back(std::this_thread::get_id());
        t_shouldExit = true;

        m_pool.m_pauseCV.notify_all();
    }
}

ThreadPool::ExitTask::ExitTask(ThreadPool& pool_)
            : ITask(Priority::ADMIN), m_pool(pool_)
{
    FunctionLog log("ThreadPool::ExitTask:: Ctor");
}

void ThreadPool::ExitTask::Execute()
{
    FunctionLog log("ThreadPool::ExitTask:: Execute");
    
    t_shouldExit = true;

    std::scoped_lock<std::mutex> lock(m_pool.m_pauseMtx);
    m_pool.m_exited.push_back(std::this_thread::get_id());
    m_pool.m_pauseCV.notify_all();
}

} // namespace cloudonus
