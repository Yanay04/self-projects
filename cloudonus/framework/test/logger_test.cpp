//**********************************************
// Written by: Yanay Shem Tov
//
//**********************************************

#include <atomic>      // std::atomic
#include <cstddef>     // std::size_t
#include <exception>   // std::exception
#include <filesystem>  // std::filesystem::create_directories, remove
#include <fstream>     // std::ifstream
#include <ios>         // std::ios_base::failure
#include <iostream>    // std::cout, std::cerr
#include <iterator>    // std::istreambuf_iterator
#include <sstream>     // std::istringstream
#include <stdexcept>   // std::runtime_error
#include <string>      // std::string, std::to_string
#include <thread>      // std::jthread
#include <vector>      // std::vector

#include "logger.hpp" // Logger and Singleton API

namespace
{

constexpr std::size_t NUM_THREADS = 4;
constexpr std::size_t MESSAGES_PER_THREAD = 20;

void Check(bool condition_, const char* description_, int* failureCount_)
{
    if (condition_)
    {
        std::cout << "[PASS] " << description_ << '\n';
    }
    else
    {
        std::cerr << "[FAIL] " << description_ << '\n';
        ++(*failureCount_);
    }
}

std::string ReadFile(const std::string& path_)
{
    std::ifstream file(path_);
    if (!file)
    {
        throw std::runtime_error("Failed to read test file: " + path_);
    }

    return std::string(std::istreambuf_iterator<char>(file),
                       std::istreambuf_iterator<char>());
}

std::size_t CountOccurrences(const std::string& text_,
                             const std::string& pattern_)
{
    std::size_t count = 0;
    std::size_t position = 0;

    while (std::string::npos !=
           (position = text_.find(pattern_, position)))
    {
        ++count;
        position += pattern_.size();
    }

    return count;
}

void SetupLogger(cloudonus::Logger* logger_,
                 const std::string& filePath_,
                 cloudonus::Logger::Level level_)
{
    std::filesystem::remove(filePath_);

    logger_->SetLogFile(filePath_);
    logger_->SetLevel(level_);
}

void TestBasicLogging(cloudonus::Logger* logger_, int* failureCount_)
{
    const std::string path = "./log/logger_basic_test.log";
    SetupLogger(logger_, path, cloudonus::Logger::Level::DEBUG);

    logger_->Log("Entered TestBasicLogging", cloudonus::Logger::Level::DEBUG,
                false, __FILE__, __LINE__);
    logger_->Log("BASIC_DEBUG", cloudonus::Logger::Level::DEBUG,
                false, __FILE__, __LINE__);
    logger_->Log("BASIC_INFO", cloudonus::Logger::Level::INFO,
                false, __FILE__, __LINE__);
    logger_->Log("BASIC_ERROR", cloudonus::Logger::Level::ERROR,
                false, __FILE__, __LINE__);

    logger_->SetLevel(cloudonus::Logger::Level::ERROR);
    logger_->Log("REJECT_DEBUG", cloudonus::Logger::Level::DEBUG,
                false, __FILE__, __LINE__);
    logger_->Log("REJECT_INFO", cloudonus::Logger::Level::INFO,
                false, __FILE__, __LINE__);
    logger_->Log("ACCEPT_ERROR", cloudonus::Logger::Level::ERROR,
                false, __FILE__, __LINE__);

    logger_->SetLevel(cloudonus::Logger::Level::INFO);
    logger_->Log("REJECT_DEBUG_AT_INFO", cloudonus::Logger::Level::DEBUG,
                false, __FILE__, __LINE__);
    logger_->Log("ACCEPT_INFO", cloudonus::Logger::Level::INFO,
                false, __FILE__, __LINE__);

    logger_->SetLevel(cloudonus::Logger::Level::DEBUG);
    logger_->Log("Exited TestBasicLogging", cloudonus::Logger::Level::DEBUG,
                false, __FILE__, __LINE__);

    const std::string content = ReadFile(path);

    Check(std::string::npos != content.find("BASIC_DEBUG") &&
              std::string::npos != content.find("BASIC_INFO") &&
              std::string::npos != content.find("BASIC_ERROR"),
          "Basic DEBUG, INFO and ERROR messages were written",
          failureCount_);

    Check(std::string::npos == content.find("REJECT_DEBUG") &&
              std::string::npos == content.find("REJECT_INFO") &&
              std::string::npos != content.find("ACCEPT_ERROR") &&
              std::string::npos != content.find("ACCEPT_INFO"),
          "Log level filtering works", failureCount_);

    Check(std::string::npos != content.find(" UTC] [") &&
              std::string::npos != content.find("[Thread: ") &&
              std::string::npos != content.find("logger_test.cpp:"),
          "Log contains date, severity, thread and source", failureCount_);
}

void ThrowExpectedException()
{
    throw std::runtime_error("EXPECTED_TEST_EXCEPTION");
}

void TestExceptionLogging(cloudonus::Logger* logger_, int* failureCount_)
{
    const std::string path = "./log/logger_exception_test.log";
    SetupLogger(logger_, path, cloudonus::Logger::Level::DEBUG);

    logger_->Log("Entered TestExceptionLogging", cloudonus::Logger::Level::DEBUG,
                false, __FILE__, __LINE__);

    bool caught = false;
    try
    {
        ThrowExpectedException();
    }
    catch (const std::runtime_error& error)
    {
        caught = true;
        logger_->Log(error.what(), cloudonus::Logger::Level::ERROR,
                    true, __FILE__, __LINE__);
    }

    logger_->Log("Exited TestExceptionLogging", cloudonus::Logger::Level::DEBUG,
                false, __FILE__, __LINE__);

    const std::string content = ReadFile(path);
    Check(caught, "Expected exception was caught", failureCount_);
    Check(std::string::npos != content.find("EXPECTED_TEST_EXCEPTION"),
          "Exception message was written to the log", failureCount_);
}

//Cocurrent test part
void WriteWorkerMessages(cloudonus::Logger* logger_, std::size_t workerIndex_,
                         std::atomic<int>* errors_)
{
    try
    {
        logger_->Log("Entered WriteWorkerMessages",
                    cloudonus::Logger::Level::DEBUG, false, __FILE__, __LINE__);

        for (std::size_t i = 0; i < MESSAGES_PER_THREAD; ++i)
        {
            const std::string message =
                "MULTI_MSG[" + std::to_string(workerIndex_) + ":" +
                std::to_string(i) + "]";

            logger_->Log(message, cloudonus::Logger::Level::INFO,
                        false, __FILE__, __LINE__);
        }

        logger_->Log("Exited WriteWorkerMessages",
                    cloudonus::Logger::Level::DEBUG, false, __FILE__, __LINE__);
    }
    catch (const std::exception&)
    {
        ++(*errors_);
    }
}

bool ValidateWorkerMessages(const std::string& content_)
{
    for (std::size_t worker = 0; worker < NUM_THREADS; ++worker)
    {
        for (std::size_t i = 0; i < MESSAGES_PER_THREAD; ++i)
        {
            const std::string marker =
                "MULTI_MSG[" + std::to_string(worker) + ":" +
                std::to_string(i) + "]";

            if (1 != CountOccurrences(content_, marker))
            {
                return false;
            }
        }
    }

    return true;
}

bool ValidateLogLines(const std::string& content_,
                      std::size_t expectedLines_)
{
    std::istringstream lines(content_);
    std::string line;
    std::size_t lineCount = 0;

    while (std::getline(lines, line))
    {
        ++lineCount;

        if (line.empty() || '[' != line[0] ||
            std::string::npos == line.find(" UTC] [") ||
            1 != CountOccurrences(line, "[Thread: ") ||
            1 != CountOccurrences(line, " | "))
        {
            return false;
        }
    }

    return expectedLines_ == lineCount;
}

void TestConcurrentLogging(cloudonus::Logger* logger_, int* failureCount_)
{
    const std::string path = "./log/logger_concurrent_test.log";
    SetupLogger(logger_, path, cloudonus::Logger::Level::DEBUG);

    logger_->Log("Entered TestConcurrentLogging",
                 cloudonus::Logger::Level::DEBUG,
                 false, __FILE__, __LINE__);

    std::atomic<int> errors(0);
    {
        std::vector<std::jthread> workers;

        for (std::size_t i = 0; i < NUM_THREADS; ++i)
        {
            workers.emplace_back([logger_, &errors, i]()
            {
                WriteWorkerMessages(logger_, i, &errors);
            });
        }
    }

    logger_->Log("Exited TestConcurrentLogging",
                 cloudonus::Logger::Level::DEBUG,
                 false, __FILE__, __LINE__);

    const std::string content = ReadFile(path);

    const std::size_t expectedLines =
        NUM_THREADS * (MESSAGES_PER_THREAD + 2) + 2;

    Check(0 == errors.load(),
          "Worker logging calls did not throw",
          failureCount_);

    Check(ValidateWorkerMessages(content),
          "All worker messages appear exactly once",
          failureCount_);

    Check(ValidateLogLines(content, expectedLines),
          "Concurrent entries have complete, separate lines",
          failureCount_);
}

void TestChangeLogFile(cloudonus::Logger* logger_, int* failureCount_)
{
    const std::string firstPath = "./log/logger_before_test.log";
    const std::string secondPath = "./log/logger_after_test.log";
    SetupLogger(logger_, firstPath, cloudonus::Logger::Level::DEBUG);
    std::filesystem::remove(secondPath);

    logger_->Log("Entered TestChangeLogFile", cloudonus::Logger::Level::DEBUG,
                false, __FILE__, __LINE__);
    logger_->Log("BEFORE_SWITCH", cloudonus::Logger::Level::INFO,
                false, __FILE__, __LINE__);

    logger_->SetLogFile(secondPath);
    logger_->Log("AFTER_SWITCH", cloudonus::Logger::Level::INFO,
                false, __FILE__, __LINE__);

    bool caught = false;
    try
    {
        logger_->SetLogFile(""); // An empty path cannot open a log file.
    }
    catch (const std::ios_base::failure&)
    {
        caught = true;
    }

    logger_->Log("AFTER_FAILED_SWITCH", cloudonus::Logger::Level::INFO,
                false, __FILE__, __LINE__);
    logger_->Log("Exited TestChangeLogFile", cloudonus::Logger::Level::DEBUG,
                false, __FILE__, __LINE__);

    const std::string firstFile = ReadFile(firstPath);
    const std::string secondFile = ReadFile(secondPath);

    //here i am checking i successfulyl changed from first file to second
    Check(std::string::npos != firstFile.find("BEFORE_SWITCH") &&
              std::string::npos == firstFile.find("AFTER_SWITCH"),
          "First file has only messages before the switch", failureCount_);
    
    //here i am checking that i sucssessfully DIDNT change to invalid file and stayed on second
    Check(std::string::npos != secondFile.find("AFTER_SWITCH") &&
              std::string::npos != secondFile.find("AFTER_FAILED_SWITCH"),
          "Second file receives new messages", failureCount_);

    //successfully threw the exception as excpeted
    Check(caught, "Invalid file path throws std::ios_base::failure",
          failureCount_);
}

using TestFunction = void (*)(cloudonus::Logger*, int*);

void RunTest(TestFunction test_, cloudonus::Logger* logger_,
             const char* name_, int* failureCount_)
{
    try
    {
        test_(logger_, failureCount_);
    }
    catch (const std::exception& error)
    {
        std::cerr << "[FAIL] " << name_ << ": " << error.what() << '\n';
        ++(*failureCount_);
    }
}

} // namespace

int main()
{
    int failureCount = 0;

    try
    {
        // The singleton opens its default file under ./log.
        std::filesystem::create_directories("./log");

        cloudonus::Logger& logger =
            *cloudonus::Singleton<cloudonus::Logger>::GetInstance();

        RunTest(TestBasicLogging, &logger, "Basic logging", &failureCount);
        RunTest(TestExceptionLogging, &logger, "Exception logging",
                &failureCount);
        RunTest(TestConcurrentLogging, &logger, "Concurrent logging",
                &failureCount);
        RunTest(TestChangeLogFile, &logger, "Changing log file",
                &failureCount);
    }
    catch (const std::exception& error)
    {
        std::cerr << "[FAIL] Logger initialization: " << error.what()
                  << '\n';
        return 1;
    }

    std::cout << "Logger tests: " << failureCount << " failure(s)\n";
    return 0 == failureCount ? 0 : 1;
}
