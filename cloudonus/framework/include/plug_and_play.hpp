//**********************************************
// Written by: Yanay Shem Tov
//
// Description: the framework's single entry point to plug & play:
//  owns a DirMonitor and an SOLoader and wires them
//**********************************************

#ifndef CLOUDONUS_PLUG_AND_PLAY_HPP
#define CLOUDONUS_PLUG_AND_PLAY_HPP

#include <string> // std::string

#include "dir_monitor.hpp"    // DirMonitor, DirEvent
#include "logger.hpp"         // Logger
#include "so_loader.hpp"      // SOLoader

namespace cloudonus
{


class PlugAndPlay
{
public:
    explicit PlugAndPlay(const std::string& pluginDir_);
    ~PlugAndPlay() noexcept;

    PlugAndPlay(const PlugAndPlay& other_) = delete;
    PlugAndPlay& operator=(const PlugAndPlay& other_) = delete;

private:
    void LoadExisting(const std::string& pluginDir_);

    DirMonitor m_monitor;
    SOLoader m_loader;
    Logger& m_logger;
};

} // namespace cloudonus

#endif // CLOUDONUS_PLUG_AND_PLAY_HPP