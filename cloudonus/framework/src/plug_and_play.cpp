//**********************************************
// Written by: Yanay Shem Tov
//
//**********************************************

#include <filesystem> // std::filesystem::directory_iterator

#include "plug_and_play.hpp" // plug_and_play API

namespace cloudonus
{
PlugAndPlay::PlugAndPlay(const std::string& pluginDir_)
    : m_monitor(pluginDir_),
    m_loader(m_monitor.GetDispatcher()),
    m_logger(*Singleton<Logger>::GetInstance())
{
    LoadExisting(pluginDir_);
    m_monitor.Run();
}

PlugAndPlay::~PlugAndPlay() noexcept
{
    m_monitor.Stop();
}

void PlugAndPlay::LoadExisting(const std::string& pluginDir)
{
    for (const auto& entry : std::filesystem::directory_iterator(pluginDir))
    {
        if (".so" == entry.path().extension())
        {
            try 
            {
                m_loader.Load(entry.path().string());
            } 
            catch (const std::exception& e) 
            {
                m_logger.Log("PlugAndPlay: can't load " + entry.path().string() +
                             ": " + e.what(),
                             Logger::Level::ERROR, true, __FILE__, __LINE__);
            }
        }
    }
}


} // namespace cloudonus