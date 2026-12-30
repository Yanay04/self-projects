//  ***********************************************
//  * Written by: Yanay Shem Tov
//  *
//  * Description: API for thread pool
//  *
//  ***********************************************

#ifndef CLOUDONUS_THREAD_POOL_HPP
#define CLOUDONUS_THREAD_POOL_HPP

#include <atomic>              // std::atomic
#include <condition_variable>  // std::condition_variable
#include <cstddef>             // std::size_t
#include <functional>          // std::function
#include <list>                // std::list
#include <memory>              // std::shared_ptr
#include <mutex>               // std::mutex
#include <thread>              // std::thread, std::thread::id, std::thread::hardware_concurrency()
#include <vector>              // std::vector

#include "i_task.hpp" // ITask Interface
#include "thread_safe_pq.hpp" // Waitable PQ API
#include "logger.hpp"       // Logger class, FunctionLog class for logging

namespace cloudonus
{

// Not reentrant: no ThreadPool method may be called 
// from a task running on one of its workers.
class ThreadPool
{
public:
    using CompareFunc = std::function<bool(std::shared_ptr<ITask>,
                                           std::shared_ptr<ITask>)>;

    explicit ThreadPool(std::size_t numberOfWorkers_ = std::size_t(std::thread::hardware_concurrency()), CompareFunc compareFunction_ = CompareFunc()
                        , bool isPaused_ = false);

    ~ThreadPool() noexcept;

    ThreadPool(const ThreadPool& other_) = delete;
    ThreadPool& operator=(const ThreadPool& other_) = delete;

    // Idempotent on a paused pool.
    // Blocks until every worker has finished its current task
    // Queued tasks wait for Continue().
    void Pause();

    // Idempotent on a running pool.
    void Continue() noexcept;

    // Idempotent. Graceful shutdown: every worker finishes the task it is
    // running and exits, queued tasks are not executed
    void Stop();

    void ReSize(std::size_t newSize_);

    void Add(std::shared_ptr<ITask> taskToAdd_);

#ifndef NDEBUG
    // Debug only: cancels and detaches all workers immediately,
    // without waiting for their running tasks.
    void ForceStop();
#endif

private:
    void ResizeShrink(std::size_t sizeToShrink_);
    void ResizeExpand(std::size_t sizeToAdd_);
    void WorkerFunc();

    class PauseTask;
    class ExitTask;

    std::shared_ptr<ITask> m_ExitTaskpill;
    ThreadSafePQ<std::shared_ptr<ITask>,std::vector<std::shared_ptr<ITask>>, CompareFunc> m_pq;
    std::atomic<bool> m_isStopped;
    std::atomic<bool> m_isPaused;

    std::size_t m_pausedWorkers;
    std::size_t m_shrinkCount;
    std::vector<std::thread::id> m_exited;

    // INFO/ERROR logs
    Logger& m_logger;

    // logs object lifetime: Entered on construction, Exited on destruction
    FunctionLog m_lifeTimeLogs{"ThreadPool"};

    std::mutex m_pauseMtx;
    std::condition_variable m_pauseCV;
    std::list<std::thread> m_threads;
};

} // namespace cloudonus

#endif // CLOUDONUS_THREAD_POOL_HPP
