//**********************************************
// Written by: Yanay Shem Tov
//
//**********************************************

#include <iostream> // std::cout
#include <stdexcept> // std::runtime_error
#include <utility>  // std::move
#include <chrono>   // std::chrono::system_clock::now
#include <format>   // std::format

#include "logger.hpp" // logger API

namespace cloudonus
{

Logger::Logger(const std::string& filePath_, Level level_)
                : m_file(filePath_, std::ios::app), m_currentLogLevel(level_)
{
}

Logger::~Logger() noexcept
{
}

void Logger::Log(const std::string& logMsg_,
                 const Level& level_,
                 const bool& isPrintToTerminal,
                 const std::string& sourceErrorFile_,
                 const int errorLineNum_)
{
    if (level_ < m_currentLogLevel)
    {
        return;
    }

    std::string line = std::string("[") + LevelToString(level_) + "] [TIME: "
                + GetTimeStamp() + "] [FILE: " + sourceErrorFile_ + ":"
                + std::to_string(errorLineNum_) + "]: " + logMsg_ + "\n";
    
    std::scoped_lock lock(m_mutex);

    if (m_file.is_open())
    {
        m_file << line;
        m_file.flush();
    }

    if (isPrintToTerminal)
    {
        std::cout << line << std::endl;
    }
}

void Logger::SetLevel(Level levelToSet_) noexcept
{
    m_currentLogLevel = levelToSet_;
}

void Logger::SetLogFile(const std::string& filePath_)
{
   std::ofstream newFile(filePath_, std::ios::app);
    if (!newFile.is_open())
    {
        throw std::runtime_error("Logger: failed to open " + filePath_);
    }

    std::scoped_lock lock(m_mutex);
    m_file = std::move(newFile);
}

// ========= Helpers =========== //
const char* Logger::LevelToString(Level level_) noexcept
{
    switch (level_) 
    {
        case Logger::Level::DEBUG:
            return "DEBUG";
            break;
        case Logger::Level::ERROR:
            return "ERROR";
            break;
        case Logger::Level::INFO:
            return "INFO";
            break;    
    }

    return "UNKNOWN";
}

std::string Logger::GetTimeStamp()
{
    auto now = std::chrono::floor<std::chrono::seconds>(std::chrono::system_clock::now());

    return std::format("{:%H:%M:%S}",
                std::chrono::zoned_time{std::chrono::current_zone(), now});
}

// =========== FunctionLog ========= //
FunctionLog::FunctionLog(const char* message_) : m_message(message_)
{
    Singleton<Logger>::GetInstance()->Log(std::string("Entered ") + message_, Logger::Level::DEBUG,
                                      false, __FILE__,  __LINE__);
}     
FunctionLog::~FunctionLog() noexcept
{
    Singleton<Logger>::GetInstance()->Log(std::string("Exited ") + m_message, Logger::Level::DEBUG,
                                      false, __FILE__, __LINE__);
}
} // namespace cloudonus