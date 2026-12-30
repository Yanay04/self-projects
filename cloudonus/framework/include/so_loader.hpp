//**********************************************
// Written by: Yanay Shem Tov
//
// Description: subscribes to a DirMonitor and loads / unloads
//  the shared objects (.so) it reports
//**********************************************

#ifndef CLOUDONUS_SO_LOADER_HPP
#define CLOUDONUS_SO_LOADER_HPP

#include <memory>        // std::unique_ptr
#include <string>        // std::string
#include <unordered_map> // std::unordered_map

#include "dir_monitor.hpp"    // DirEvent
#include "logger.hpp"         // Logger
#include "message_broker.hpp" // Dispatcher, CallBack

namespace cloudonus
{


class SOLoader
{
public:
    explicit SOLoader(Dispatcher<DirEvent>* dispatcher_);
    ~SOLoader() noexcept = default;

    SOLoader(const SOLoader& other_) = delete;
    SOLoader& operator=(const SOLoader& other_) = delete;

    void Load(const std::string& soPath_);

private:
using Handle = std::unique_ptr<void, int (*)(void*)>;
    void OnDirEvent(const DirEvent& event_);   
    void OnDispatcherDeath();   
    void Unload(const std::string& soPath_) noexcept; 
    static bool IsSharedObject(const std::string& path_) noexcept;

    std::unordered_map<std::string, Handle> m_handles;
    Logger& m_logger;
    CallBack<DirEvent, SOLoader> m_callback;
};

} // namespace cloudonus

#endif // CLOUDONUS_SO_LOADER_HPP
