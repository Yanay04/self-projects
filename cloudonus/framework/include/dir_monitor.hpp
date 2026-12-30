//**********************************************
// Written by: Yanay Shem Tov
//
// Description: watches a directory with inotify and publishes
//  file added / removed events through a Dispatcher
//**********************************************

#ifndef CLOUDONUS_DIR_MONITOR_HPP
#define CLOUDONUS_DIR_MONITOR_HPP

#include <atomic>  // std::atomic
#include <cstddef> // std::size_t
#include <string>  // std::string
#include <thread>  // std::thread

#include "logger.hpp"         // Logger
#include "message_broker.hpp" // Dispatcher

namespace cloudonus
{

struct DirEvent
{
    enum class Type
    {
        ADDED,
        REMOVED
    };

    Type m_type;
    std::string m_path;
};

class DirMonitor
{
public:
    explicit DirMonitor(const std::string& dirPath_);
    ~DirMonitor() noexcept;

    DirMonitor(const DirMonitor& other_) = delete;
    DirMonitor& operator=(const DirMonitor& other_) = delete;

    void Run();                                // starts the thread; logic_error after Stop
    void Stop() noexcept;                      // rm_watch + join; idempotent

    Dispatcher<DirEvent>* GetDispatcher() noexcept;

private:
    void MonitorLoop() noexcept;
    bool HandleEvents(const char* buffer_, std::size_t size_) noexcept; // false = watch removed

    std::string m_dirPath;
    int m_inotifyFD = -1;
    int m_watchID = -1;
    std::atomic<bool> m_isRunning{false};
    Logger& m_logger;
    Dispatcher<DirEvent> m_dispatcher;
    std::thread m_thread;
};

} // namespace cloudonus

#endif // CLOUDONUS_DIR_MONITOR_HPP
