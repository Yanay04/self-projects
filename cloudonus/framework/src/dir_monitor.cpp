//**********************************************
// Written by: Yanay Shem Tov
//
//**********************************************

#include <cerrno>        // errno, EINTR
#include <cstring>       // std::strerror
#include <stdexcept>     // std::logic_error
#include <sys/inotify.h> // inotify_init1, inotify_add_watch, inotify_rm_watch, inotify_event
#include <system_error>  // std::system_error
#include <unistd.h>      // read, close

#include "dir_monitor.hpp" // DirMonitor API
#include "logger.hpp"      // Logger, FunctionLog

namespace cloudonus
{

namespace detail
{

ssize_t ReadEvents(int fd_, char* buffer_, std::size_t size_) noexcept;

bool IsFileEvent(const inotify_event& event_) noexcept;

DirEvent ToDirEvent(const inotify_event& event_, const std::string& dirPath_);
} // namespace detail

const int BUFFER_SIZE = 4096;

DirMonitor::DirMonitor(const std::string& dirPath_)
    : m_dirPath(dirPath_),
      m_logger(*Singleton<Logger>::GetInstance()),
      m_dispatcher()
{
    FunctionLog log("DirMonitor::DirMonitor");

    m_inotifyFD = inotify_init1(IN_CLOEXEC);
    if (-1 == m_inotifyFD)
    {
        throw std::system_error(errno, std::system_category(),
                                "DirMonitor: inotify_init1 " + m_dirPath);
    }

    m_watchID = inotify_add_watch(m_inotifyFD, m_dirPath.c_str(),
                                  IN_CLOSE_WRITE | IN_MOVED_TO |
                                  IN_DELETE | IN_MOVED_FROM | IN_ONLYDIR);
    if (-1 == m_watchID)
    {
        const int savedErrno = errno;
        close(m_inotifyFD);
        throw std::system_error(savedErrno, std::system_category(),
                                "DirMonitor: inotify_add_watch " + m_dirPath);
    }
}

DirMonitor::~DirMonitor() noexcept
{
    Stop();
    close(m_inotifyFD);
}

void DirMonitor::Run()
{
    FunctionLog log("DirMonitor::Run");

    if (-1 == m_watchID)
    {
        throw std::logic_error("DirMonitor::Run: called after Stop");
    }

    m_isRunning = true;

    try
    {
        m_thread = std::thread(&DirMonitor::MonitorLoop, this);
    }
    catch (const std::system_error& e_)
    {
        m_isRunning = false;
        m_logger.Log(std::string("DirMonitor::Run: can't create thread: ") + e_.what(),
                     Logger::Level::ERROR, true, __FILE__, __LINE__);
        throw;
    }
    catch (const std::bad_alloc& e_)
    {
        m_isRunning = false;
        m_logger.Log(std::string("DirMonitor::Run: out of memory: ") + e_.what(),
                     Logger::Level::ERROR, true, __FILE__, __LINE__);
        throw;
    }
}

void DirMonitor::Stop() noexcept
{
    FunctionLog log("DirMonitor::Stop");

    if (!m_thread.joinable())
    {
        return;
    }

    m_isRunning = false;

    if (-1 == inotify_rm_watch(m_inotifyFD, m_watchID))
    {
        m_logger.Log(std::string("DirMonitor::Stop: inotify_rm_watch: ") + std::strerror(errno),
                     Logger::Level::ERROR, true, __FILE__, __LINE__);
    }

    m_watchID = -1;

    m_thread.join();
}

Dispatcher<DirEvent>* DirMonitor::GetDispatcher() noexcept
{
    return &m_dispatcher;
}

void DirMonitor::MonitorLoop() noexcept
{
    alignas(inotify_event) char buffer[BUFFER_SIZE];

    while (m_isRunning)
    {
        const ssize_t bytesRead = detail::ReadEvents(m_inotifyFD, buffer, BUFFER_SIZE);
        if (-1 == bytesRead)
        {
            m_logger.Log(std::string("DirMonitor::MonitorLoop: read: ") + std::strerror(errno),
                         Logger::Level::ERROR, true, __FILE__, __LINE__);
            return;
        }

        if (!HandleEvents(buffer, bytesRead))
        {
            return;
        }
    }
}

// ====== Helpers ====== //
bool DirMonitor::HandleEvents(const char* buffer_, std::size_t size_) noexcept
{
    std::size_t offset = 0;
    while (offset < size_)
    {
        const inotify_event* event =
            reinterpret_cast<const inotify_event*>(buffer_ + offset);

        if (event->mask & IN_IGNORED)
        {
            return false;
        }

        try
        {
            if (detail::IsFileEvent(*event))
            {
                m_dispatcher.NotifyAll(detail::ToDirEvent(*event, m_dirPath));
            }
        }
        catch (const std::exception& e_)
        {
            m_logger.Log(std::string("DirMonitor: subscriber threw: ") + e_.what(),
                         Logger::Level::ERROR, true, __FILE__, __LINE__);
        }

        offset += sizeof(inotify_event) + event->len;
    }

    return true;
}

ssize_t detail::ReadEvents(int fd_, char* buffer_, std::size_t size_) noexcept
{
    ssize_t bytesRead = -1;

    do
    {
        bytesRead = read(fd_, buffer_, size_);
    } while (-1 == bytesRead && EINTR == errno);

    return bytesRead;
}


bool detail::IsFileEvent(const inotify_event& event_) noexcept
{
    return (0 < event_.len) && !(event_.mask & IN_ISDIR);
}


DirEvent detail::ToDirEvent(const inotify_event& event_, const std::string& dirPath_)
{
    DirEvent::Type type = DirEvent::Type::REMOVED;

    if (event_.mask & (IN_CLOSE_WRITE | IN_MOVED_TO))
    {
        type = DirEvent::Type::ADDED;
    }

    return {type, dirPath_ + "/" + event_.name};
}

} // namespace cloudonus
