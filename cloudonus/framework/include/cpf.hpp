//**********************************************
// Written by: Yanay Shem Tov
//
// Description: command processing framework - activates the generic framework:
//  waits on input sources (epoll), turns every input into a task through
//  the Factory and runs it on the ThreadPool. Tasks may come from plugins.
//
//**********************************************

#ifndef CLOUDONUS_CPF_HPP
#define CLOUDONUS_CPF_HPP

#include <atomic>        // std::atomic
#include <cerrno>        // errno
#include <cstddef>       // std::size_t
#include <cstdint>       // std::uint64_t
#include <exception>     // std::exception
#include <iostream>      // std::cerr
#include <memory>        // std::shared_ptr
#include <new>           // std::bad_alloc
#include <stdexcept>     // std::logic_error
#include <string>        // std::string
#include <system_error>  // std::system_error, std::system_category, std::error_code
#include <thread>        // std::thread::hardware_concurrency
#include <unordered_map> // std::unordered_map
#include <vector>        // std::vector

#include <sys/epoll.h>   // epoll_create1, epoll_ctl, epoll_event
#include <sys/eventfd.h> // eventfd
#include <unistd.h>      // close, read, write

#include "factory.hpp"        // Factory API
#include "i_input_source.hpp" // Input Source Interface API
#include "logger.hpp"         // Logger API
#include "plug_and_play.hpp"  // Plug and Play API
#include "singleton.hpp"      // Singleton API
#include "thread_pool.hpp"    // Thread Pool API

namespace cloudonus
{

class ICPFTask;

template <typename Key, typename Args>
class CPF
{
public:
    using TaskFactory = Factory<Key, std::shared_ptr<ICPFTask>, Args>;

    using CreateFunc = typename TaskFactory::CreateFunc;

    explicit CPF(const std::string& pathToPluginDir_,
                 const std::string& PathToLogFile_,
                 std::size_t numThreads_ = std::size_t(std::thread::hardware_concurrency()));

    ~CPF() noexcept;

    CPF(const CPF& other_) = delete;
    CPF& operator=(const CPF& other_) = delete;

    // Registers a task creation function; an existing key_ is overwritten.
    void ConfigTask(const Key& key_, CreateFunc creator_);

    // Registers an input source for event monitoring.
    // UB if called while Run() runs.
    void ConfigInputSource(IInputSource<Key, Args>& source_);

    // Starts the blocking event loop. Returns after Stop() or when a source
    // is closed.
    void Run();

    // Requests framework shutdown and wakes Run().
    // After Stop(): Run() reads no more input and submits no new tasks, then
    // returns. Tasks already running finish
    void Stop() noexcept;

private:
    static const int MAX_EVENTS = 64;

    // Non-copyable RAII owner of a single file descriptor.
    class UniqueFD
    {
    public:
        explicit UniqueFD(int fd_, const std::string& errorMsg_);
        ~UniqueFD() noexcept;

        UniqueFD(const UniqueFD& other_) = delete;
        UniqueFD& operator=(const UniqueFD& other_) = delete;

        int GetFd() const noexcept;

    private:
        int m_fd;
    }; // class UniqueFD

    static Logger* InitLogger(const std::string& pathToLogFile_);
    static UniqueFD CreateEpollFd();
    static UniqueFD CreateStopFd();
    void AddStopFdToEpoll();

    // Handles the numEvents_ ready events returned by epoll_wait.
    bool HandleEvents(const epoll_event* events_, int numEvents_);

    // Empties the stop eventfd. Errors are logged: the loop stops anyway.
    void DrainStopFd();

    // Removes from the Factory every key registered through ConfigTask.
    // Called from the dtor: errors are reported to stderr, never thrown.
    void UnregisterTasks() noexcept;

    Logger* m_logger;
    TaskFactory* m_factory;

    // epoll instance Run() waits on: every input source fd + m_stopFd.
    UniqueFD m_epollFd;

    // eventfd that Stop() writes to, so Run() wakes up from epoll_wait.
    UniqueFD m_stopFd;

    std::atomic<bool> m_stopRequested;

    // Non-owning input source pointers.
    std::unordered_map<int, IInputSource<Key, Args>*> m_sources;

    // Keys registered through ConfigTask, removed from the Factory in the dtor
    // so no creator outlives the CPF.
    std::vector<Key> m_registeredKeys;

    PlugAndPlay m_plugAndPlay;
    ThreadPool m_threadPool;
};

// =========== Implementation ==============
template <typename Key, typename Args>
CPF<Key, Args>::CPF(const std::string& pathToPluginDir_,
                    const std::string& PathToLogFile_,
                    std::size_t numThreads_)
        : m_logger(InitLogger(PathToLogFile_))
        , m_factory(Singleton<TaskFactory>::GetInstance())
        , m_epollFd(CreateEpollFd())
        , m_stopFd(CreateStopFd())
        , m_stopRequested(false)
        , m_sources()
        , m_registeredKeys()
        , m_plugAndPlay(pathToPluginDir_)
        , m_threadPool(numThreads_)
{
    AddStopFdToEpoll();
}

template <typename Key, typename Args>
CPF<Key, Args>::~CPF() noexcept
{
    FunctionLog log("CPF::~CPF");

    UnregisterTasks();
}

template <typename Key, typename Args>
void CPF<Key, Args>::ConfigTask(const Key& key_, CreateFunc creator_)
{
    m_registeredKeys.push_back(key_);

    try
    {
        m_factory->Register(key_, creator_);
    }
    catch (const std::exception&)
    {
        m_registeredKeys.pop_back();

        throw;
    }
}

template <typename Key, typename Args>
void CPF<Key, Args>::ConfigInputSource(IInputSource<Key, Args>& source_)
{
    int sourceFd = source_.GetFd();
    auto iterator = m_sources.find(sourceFd);
    if (m_sources.end() != iterator)
    {
        throw std::logic_error("CPF: fd already exist");
    }

    m_sources[sourceFd] = &source_;

    epoll_event event{};
    event.events = EPOLLIN;
    event.data.fd = sourceFd;

    if (-1 == epoll_ctl(m_epollFd.GetFd(), EPOLL_CTL_ADD, sourceFd, &event))
    {
        m_sources.erase(sourceFd);
        throw std::system_error(errno, std::system_category(), "CPF: epoll_ctl ADD source");
    }
}

template <typename Key, typename Args>
void CPF<Key, Args>::Run()
{
    epoll_event events[MAX_EVENTS];

    try
    {
        while (!m_stopRequested.load())
        {
            const int numOfEvents = epoll_wait(m_epollFd.GetFd(), events, MAX_EVENTS, -1);

            if (-1 == numOfEvents && EINTR == errno)
            {
                continue;
            }

            if (-1 == numOfEvents)
            {
                throw std::system_error(errno, std::system_category(), "CPF: epoll_wait");
            }

            if (!HandleEvents(events, numOfEvents))
            {
                break;
            }
        }
    }
    catch (const std::exception& e)
    {
        m_logger->Log(std::string("CPF::Run stopped: ") + e.what(),
                      Logger::Level::ERROR, true, __FILE__, __LINE__);

        throw;
    }
}

template <typename Key, typename Args>
void CPF<Key, Args>::Stop() noexcept
{
    m_stopRequested.store(true);

    const std::uint64_t value = 1;
    ssize_t written = -1;

    do
    {
        written = write(m_stopFd.GetFd(), &value, sizeof(value));
    }
    while (-1 == written && EINTR == errno);

    // EAGAIN: the counter is already non-zero, so epoll_wait wakes anyway
    if (-1 != written || EAGAIN == errno)
    {
        return;
    }

    const int writeError = errno;

    try
    {
        m_logger->Log("CPF::Stop: write to stop fd failed: " +
                      std::error_code(writeError, std::system_category()).message(),
                      Logger::Level::ERROR, true, __FILE__, __LINE__);
    }
    catch (const std::bad_alloc&)
    {
        std::cerr << "CPF::Stop: write to stop fd failed (out of memory while logging)\n";
    }
    catch (const std::system_error&)
    {
        std::cerr << "CPF::Stop: write to stop fd failed (logger error)\n";
    }
    catch (const std::exception&)
    {
        std::cerr << "CPF::Stop: write to stop fd failed\n";
    }
}

// ======== UniqueFD ======== //
template <typename Key, typename Args>
CPF<Key, Args>::UniqueFD::UniqueFD(int fd_, const std::string& errorMsg_)
    : m_fd(fd_)
{
    if (-1 == m_fd)
    {
        throw std::system_error(errno, std::system_category(), errorMsg_);
    }
}

template <typename Key, typename Args>
CPF<Key, Args>::UniqueFD::~UniqueFD() noexcept
{
    close(m_fd);
}

template <typename Key, typename Args>
int CPF<Key, Args>::UniqueFD::GetFd() const noexcept
{
    return m_fd;
}

// ======== Helpers ======== //
template <typename Key, typename Args>
Logger* CPF<Key, Args>::InitLogger(const std::string& pathToLogFile_)
{
    Logger* logger = Singleton<Logger>::GetInstance();
    logger->SetLogFile(pathToLogFile_);

    return logger;
}

template <typename Key, typename Args>
typename CPF<Key, Args>::UniqueFD CPF<Key, Args>::CreateEpollFd()
{
    return UniqueFD(epoll_create1(EPOLL_CLOEXEC), "CPF: epoll_create1");
}

template <typename Key, typename Args>
typename CPF<Key, Args>::UniqueFD CPF<Key, Args>::CreateStopFd()
{
    return UniqueFD(eventfd(0, EFD_NONBLOCK | EFD_CLOEXEC), "CPF: eventfd");
}

template <typename Key, typename Args>
void CPF<Key, Args>::AddStopFdToEpoll()
{
    epoll_event event{};
    event.events = EPOLLIN;
    event.data.fd = m_stopFd.GetFd();

    if (-1 == epoll_ctl(m_epollFd.GetFd(), EPOLL_CTL_ADD, m_stopFd.GetFd(), &event))
    {
        throw std::system_error(errno, std::system_category(), "CPF: epoll_ctl ADD stopFd");
    }
}

template <typename Key, typename Args>
bool CPF<Key, Args>::HandleEvents(const epoll_event* events_, int numEvents_)
{
    for (int i = 0; i < numEvents_; ++i)
    {
        if (m_stopRequested.load())
        {
            return false;
        }

        const int fd = events_[i].data.fd;

        if (m_stopFd.GetFd() == fd)
        {
            DrainStopFd();

            return false;
        }

        if (events_[i].events & (EPOLLHUP | EPOLLERR))
        {
            return false;
        }

        std::pair<Key, Args> request = m_sources.at(fd)->ReceiveInput();

        m_threadPool.Add(m_factory->Get(request.first, request.second));
    }

    return true;
}

template <typename Key, typename Args>
void CPF<Key, Args>::DrainStopFd()
{
    std::uint64_t counter = 0;
    ssize_t bytesRead = -1;

    do
    {
        bytesRead = read(m_stopFd.GetFd(), &counter, sizeof(counter));
    }
    while (-1 == bytesRead && EINTR == errno);

    if (-1 != bytesRead || EAGAIN == errno)
    {
        return;
    }

    m_logger->Log("CPF: read from stop fd failed: " +
                std::error_code(errno, std::system_category()).message(),
                Logger::Level::ERROR, true, __FILE__, __LINE__);
}

template <typename Key, typename Args>
void CPF<Key, Args>::UnregisterTasks() noexcept
{
    for (const Key& key : m_registeredKeys)
    {
        try
        {
            m_factory->Remove(key);
        }
        catch (const std::system_error&)
        {
            std::cerr << "CPF: failed to unregister a task (lock error)\n";
        }
        catch (const std::exception&)
        {
            std::cerr << "CPF: failed to unregister a task\n";
        }
    }
}

} // namespace cloudonus

#endif // CLOUDONUS_CPF_HPP