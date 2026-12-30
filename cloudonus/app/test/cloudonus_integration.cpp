//**********************************************
// Written by: Yanay Shem Tov
//
//**********************************************

#include <atomic>     // std::atomic
#include <cstddef>    // std::size_t
#include <cstdlib>    // EXIT_SUCCESS, EXIT_FAILURE
#include <exception>  // std::exception
#include <filesystem> // std::filesystem
#include <iostream>   // std::cout, std::cerr
#include <limits>     // std::numeric_limits
#include <memory>     // std::shared_ptr, std::make_shared
#include <stdexcept>  // std::invalid_argument, std::runtime_error
#include <string>     // std::string, std::stoull

#include "cpf.hpp"
#include "driver_data.hpp"
#include "driver_data_decorator.hpp"
#include "logger.hpp"
#include "nbd_communicator.hpp"
#include "nbd_input_source.hpp"
#include "ram_storage.hpp"
#include "read_task.hpp"
#include "signal_input_source.hpp"
#include "singleton.hpp"
#include "stdin_input_source.hpp"
#include "stop_task.hpp"
#include "write_task.hpp"

// test_plugin.so counts its loads / unloads here (found through -rdynamic);
// without this definition dlopen fails with "undefined symbol"
extern "C"
{
std::atomic<int> g_pluginLiveCount = 0;
}

static const std::size_t BYTES_IN_MIB = 1024 * 1024;
static const std::size_t BLOCK_SIZE = 4096;
static const std::size_t NUM_THREADS = 4;
static const int EXPECTED_ARGC = 5;

static std::size_t ParseStorageSize(const std::string& size_);

static void ValidatePaths(const std::string& devicePath_, const std::string& pluginDirectory_,
                          const std::string& logFile_);

static void RunApplication(const std::string& devicePath_, std::size_t storageSize_,
                           const std::string& pluginDirectory_, const std::string& logFile_);

static void SafeLog(cloudonus::Logger* logger_, const char* message_, cloudonus::Logger::Level level_,
                    const char* file_, int line_) noexcept;

int main(int argc, char* argv[])
{
    if (EXPECTED_ARGC != argc)
    {
        std::cerr << "Usage: " << argv[0] << " <device_path>" << " <size_in_mib>"
                  << " <plugin_directory>" << " <log_file>\n";

        return EXIT_FAILURE;
    }

    cloudonus::Logger* logger = nullptr;

    try
    {
        const std::string devicePath(argv[1]);
        const std::size_t storageSize = ParseStorageSize(argv[2]);
        const std::string pluginDirectory(argv[3]);
        const std::string logFile(argv[4]);

        ValidatePaths(devicePath, pluginDirectory, logFile);

        logger = cloudonus::Singleton<cloudonus::Logger>::GetInstance();

        logger->SetLevel(cloudonus::Logger::Level::DEBUG);
        logger->SetLogFile(logFile);

        SafeLog(logger, "CloudOnUs application starting", cloudonus::Logger::Level::INFO, __FILE__,
                __LINE__);

        RunApplication(devicePath, storageSize, pluginDirectory, logFile);

        SafeLog(logger, "CloudOnUs application stopped successfully", cloudonus::Logger::Level::INFO,
                __FILE__, __LINE__);
    }
    catch (const std::exception& error)
    {
        SafeLog(logger, error.what(), cloudonus::Logger::Level::ERROR, __FILE__, __LINE__);

        return EXIT_FAILURE;
    }
    catch (...)
    {
        SafeLog(logger, "Unknown application failure", cloudonus::Logger::Level::ERROR, __FILE__,
                __LINE__);

        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}

// Application configuration and execution

static void RunApplication(const std::string& devicePath_, std::size_t storageSize_,
                           const std::string& pluginDirectory_, const std::string& logFile_)
{
    cloudonus::Logger* logger = cloudonus::Singleton<cloudonus::Logger>::GetInstance();

    cloudonus::FunctionLog functionLog(__func__);

    // first: blocks SIGINT / SIGTERM before the CPF and the driver create threads
    cloudonus::SignalInputSource signalSource;

    cloudonus::StdinInputSource stdinSource;

    cloudonus::RamStorage storage(storageSize_);

    SafeLog(logger, "RAM storage initialized", cloudonus::Logger::Level::DEBUG, __FILE__, __LINE__);

    cloudonus::NBDCommunicator driver(devicePath_, storageSize_);

    cloudonus::NBDInputSource inputSource(storage, driver);

    // last: destroyed first, so its workers stop while the driver, the storage
    // and every input source still exist
    cloudonus::CPF<cloudonus::DriverData::OperationType, std::shared_ptr<cloudonus::DriverDataDecorator>> cpf(
        pluginDirectory_, logFile_, NUM_THREADS);

    try
    {
        cpf.ConfigTask(cloudonus::DriverData::OperationType::READ,
                       [](std::shared_ptr<cloudonus::DriverDataDecorator> data_)
        {
            return std::make_shared<cloudonus::ReadTask>(data_);
        });

        cpf.ConfigTask(cloudonus::DriverData::OperationType::WRITE,
                       [](std::shared_ptr<cloudonus::DriverDataDecorator> data_)
        {
            return std::make_shared<cloudonus::WriteTask>(data_);
        });

        // DISCONNECT never comes from the NBD source (it throws on NBD_CMD_DISC),
        // so the stdin and signal sources use it as the "stop" key
        cpf.ConfigTask(cloudonus::DriverData::OperationType::DISCONNECT,
                       [&cpf](std::shared_ptr<cloudonus::DriverDataDecorator>)
        {
            return std::make_shared<cloudonus::StopTask>(cpf);
        });

        cpf.ConfigInputSource(inputSource);
        cpf.ConfigInputSource(stdinSource);
        cpf.ConfigInputSource(signalSource);

        SafeLog(logger, "Application configuration completed", cloudonus::Logger::Level::INFO, __FILE__,
                __LINE__);

        std::cout << "Device: " << devicePath_ << '\n'
                  << "Storage: " << storageSize_ / BYTES_IN_MIB << " MiB\n"
                  << "Workers: " << NUM_THREADS << '\n'
                  << "Plugin directory: " << pluginDirectory_ << '\n'
                  << "Log file: " << logFile_ << '\n'
                  << "Unmount the filesystem before stopping.\n"
                  << "Press Enter or Ctrl+C to stop.\n";

        SafeLog(logger, "Starting application event loop", cloudonus::Logger::Level::INFO, __FILE__,
                __LINE__);

        cpf.Run();
    }
    catch (const std::exception&)
    {
        cpf.Stop();

        if (cloudonus::DriverData::Status::SUCCESS != driver.Disconnect())
        {
            SafeLog(logger, "NBD disconnect failed during cleanup", cloudonus::Logger::Level::ERROR,
                    __FILE__, __LINE__);
        }

        throw;
    }
    catch (...)
    {
        cpf.Stop();

        if (cloudonus::DriverData::Status::SUCCESS != driver.Disconnect())
        {
            SafeLog(logger, "NBD disconnect failed during cleanup", cloudonus::Logger::Level::ERROR,
                    __FILE__, __LINE__);
        }

        throw;
    }

    SafeLog(logger, "Application shutdown started", cloudonus::Logger::Level::INFO, __FILE__, __LINE__);

    cpf.Stop();

    if (cloudonus::DriverData::Status::SUCCESS != driver.Disconnect())
    {
        throw std::runtime_error("NBD disconnect failed");
    }

    SafeLog(logger, "NBD driver disconnected successfully", cloudonus::Logger::Level::INFO, __FILE__,
            __LINE__);
}

// Argument validation

static std::size_t ParseStorageSize(const std::string& size_)
{
    if (size_.empty() || (std::string::npos != size_.find_first_not_of("0123456789")))
    {
        throw std::invalid_argument("Invalid storage size");
    }

    std::size_t parsedCharacters = 0;

    const unsigned long long sizeInMiB = std::stoull(size_, &parsedCharacters);

    if ((0 == sizeInMiB) || (size_.size() != parsedCharacters))
    {
        throw std::invalid_argument("Invalid storage size");
    }

    if (sizeInMiB > std::numeric_limits<std::size_t>::max() / BYTES_IN_MIB)
    {
        throw std::overflow_error("Storage size overflow");
    }

    const std::size_t storageSize = static_cast<std::size_t>(sizeInMiB) * BYTES_IN_MIB;

    if (0 != storageSize % BLOCK_SIZE)
    {
        throw std::invalid_argument("Invalid block alignment");
    }

    return storageSize;
}

static void ValidatePaths(const std::string& devicePath_, const std::string& pluginDirectory_,
                          const std::string& logFile_)
{
    const std::filesystem::path devicePath(devicePath_);
    const std::filesystem::path pluginPath(pluginDirectory_);
    const std::filesystem::path logPath(logFile_);

    if (!devicePath.is_absolute() || !std::filesystem::is_block_file(devicePath))
    {
        throw std::invalid_argument("Invalid NBD device path");
    }

    if (!pluginPath.is_absolute() || !std::filesystem::is_directory(pluginPath))
    {
        throw std::invalid_argument("Invalid plugin directory");
    }

    if (!logPath.is_absolute() || logPath.filename().empty() ||
        !std::filesystem::is_directory(logPath.parent_path()))
    {
        throw std::invalid_argument("Invalid log file path");
    }

    if (std::filesystem::exists(logPath) && !std::filesystem::is_regular_file(logPath))
    {
        throw std::invalid_argument("Invalid log file type");
    }
}

// Safe logging with terminal fallback

static void SafeLog(cloudonus::Logger* logger_, const char* message_, cloudonus::Logger::Level level_,
                    const char* file_, int line_) noexcept
{
    try
    {
        if (nullptr != logger_)
        {
            logger_->Log(message_, level_, true, file_, line_);
        }
        else
        {
            std::cerr << message_ << '\n';
        }
    }
    catch (const std::exception&)
    {
        std::cerr << message_ << '\n';
    }
    catch (...)
    {
        std::cerr << message_ << '\n';
    }
}