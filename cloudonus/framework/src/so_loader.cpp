//**********************************************
// Written by: Yanay Shem Tov
//**********************************************

#include <dlfcn.h>      // dlopen, dlclose, dlerror

#include "so_loader.hpp" // SOLoader API
#include "logger.hpp"    // Logger, FunctionLog

namespace cloudonus
{

SOLoader::SOLoader(Dispatcher<DirEvent>* dispatcher_)
    : m_handles(),
      m_logger(*Singleton<Logger>::GetInstance()),
      m_callback(dispatcher_, *this, &SOLoader::OnDirEvent,
                &SOLoader::OnDispatcherDeath)
{
}

void SOLoader::Load(const std::string& soPath_)
{
        FunctionLog log("SOLoader::Load");

    if (m_handles.end() != m_handles.find(soPath_))
    {
         m_logger.Log("SOLoader::Load: already loaded " + soPath_,
                    Logger::Level::INFO, false, __FILE__, __LINE__);
        return;
    }

    Handle handle(dlopen(soPath_.c_str(), RTLD_NOW | RTLD_LOCAL), &dlclose);
    if (!handle)
    {
        throw std::runtime_error(std::string("SOLoader: ") + dlerror());
    }

    m_handles.emplace(soPath_, std::move(handle));
}


void SOLoader::OnDirEvent(const DirEvent& event_)
{
    FunctionLog log("SoLoader::OnDirEvent");

    if (!IsSharedObject(event_.m_path)) 
    {
        return;
    }

    if (DirEvent::Type::ADDED == event_.m_type) 
    {
        try 
        {
            Load(event_.m_path);
        } 
        catch (const std::exception& e) 
        {
            m_logger.Log(std::string("SOLoader: load failed: ") + e.what(),
                     Logger::Level::ERROR, true, __FILE__, __LINE__);
        }
    }
    else if (DirEvent::Type::REMOVED == event_.m_type) 
    {
        Unload(event_.m_path);
    }
}

void SOLoader::OnDispatcherDeath()
{
    m_logger.Log("SOLoader: dispatcher died before the loader",
                Logger::Level::ERROR, true, __FILE__, __LINE__);
}

void SOLoader::Unload(const std::string& soPath_) noexcept
{
    FunctionLog log("SOLoader::Unload");

    if (0 == m_handles.erase(soPath_)) 
    {
        m_logger.Log("SOLoader::Unload: not loaded " + soPath_,
                 Logger::Level::INFO, false, __FILE__, __LINE__);
    }
}

bool SOLoader::IsSharedObject(const std::string& path_) noexcept
{
    return path_.ends_with(".so");
}

} // namespace cloudonus