//  ***********************************************
//  * Written by: Yanay Shem Tov
//  *
//  * Description: API for Logger
//  *
//  ***********************************************


#ifndef CLOUDONUS_LOGGER_HPP
#define CLOUDONUS_LOGGER_HPP

#include <fstream> // std::ofstream
#include <mutex>   // std::mutex
#include <string>  // std::string

#include "singleton.hpp" //singleton API

namespace cloudonus
{

class  Logger
{
public:
    enum class Level
    {
        DEBUG = 0,
        INFO = 1,
        ERROR = 2
    };
    
    Logger(const Logger& other_) = delete;
    Logger& operator=(const Logger& other_) = delete;
    ~Logger() noexcept;
    
    void Log(const std::string& logMsg_, 
            const Level& level_ = Level::ERROR,
            const bool& isPrintToTerminal = false,
            const std::string& sourceErrorFile_ = __FILE__,
            const int errorLineNum_ = __LINE__);
            
    void SetLevel(Level levelToSet_) noexcept;
    void SetLogFile(const std::string& filePath_);
    
private:
    explicit Logger(const std::string& filePath_ = "./log/cloudonuslogs.txt",  Level level_ = Level::ERROR);
    friend class Singleton<Logger>;

    const char* LevelToString(Level level_) noexcept;
    std::string GetTimeStamp();
    
    std::ofstream m_file;
    Level m_currentLogLevel;
    std::mutex m_mutex; 
}; // class Logger

class FunctionLog
{
public:
    explicit FunctionLog(const char* name_);
    ~FunctionLog() noexcept;
    FunctionLog(const FunctionLog&) = delete;
    FunctionLog& operator=(const FunctionLog&) = delete;
private:
    const char* m_message;
}; // class FunctionLog

} //namespace cloudonus
    
#endif // CLOUDONUS_LOGGER_HPP