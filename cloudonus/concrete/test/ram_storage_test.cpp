// Tests the NBD communicator lifecycle and error handling.

#include <chrono>    // std::chrono::seconds
#include <cstddef>   // std::size_t
#include <cstdint>   // std::uint64_t, std::uint32_t
#include <exception> // std::exception
#include <iostream>  // std::cout, std::cerr, std::endl
#include <limits>    // std::numeric_limits
#include <stdexcept> // std::invalid_argument, std::overflow_error
#include <thread>    // std::this_thread::sleep_for

#include "driver_data.hpp"      // cloudonus::DriverData::Status
#include "nbd_communicator.hpp" // cloudonus::NBDCommunicator

/****************** Constants ******************/

static constexpr std::size_t DEVICE_SIZE_IN_BYTES = 1024 * 1024;
static constexpr std::uint64_t BLOCKS_AMOUNT = 256;
static constexpr std::uint32_t BLOCK_SIZE_IN_BYTES = 4096;

/****************** Helpers ******************/

static int Check(bool condition_, const char* testName_);

/****************** Tests ******************/

static int TestLifecycle();
static int TestBlockConstructor();
static int TestZeroBlockSize();
static int TestSizeOverflow();
static int TestInvalidDevicePath();
static int TestDisconnect();

int main()
{
    int failures = 0;

    failures += TestZeroBlockSize();
    failures += TestSizeOverflow();
    failures += TestInvalidDevicePath();

    failures += TestLifecycle();
    failures += TestBlockConstructor();
    failures += TestDisconnect();

    if (0 == failures)
    {
        std::cout << "[PASS] All NBDCommunicator tests passed" << std::endl;
    }
    else
    {
        std::cerr << "[FAIL] " << failures << " NBDCommunicator check(s) failed" << std::endl;
    }

    return failures;
}

/****************** Helpers Implementation ******************/

static int Check(bool condition_, const char* testName_)
{
    if (!condition_)
    {
        std::cerr << "[FAIL] " << testName_ << std::endl;

        return 1;
    }

    return 0;
}

/****************** Tests Implementation ******************/

static int TestLifecycle()
{
    int failures = 0;
    bool firstCycleSucceeded = false;
    bool secondCycleSucceeded = false;

    try
    {
        {
            cloudonus::NBDCommunicator communicator("/dev/nbd0", DEVICE_SIZE_IN_BYTES);

            std::this_thread::sleep_for(std::chrono::seconds(3));
        }

        firstCycleSucceeded = true;

        {
            cloudonus::NBDCommunicator communicator("/dev/nbd0", DEVICE_SIZE_IN_BYTES);

            std::this_thread::sleep_for(std::chrono::seconds(3));
        }

        secondCycleSucceeded = true;
    }
    catch (const std::exception& error_)
    {
        std::cerr << "[FAIL] Lifecycle exception: " << error_.what() << std::endl;
    }

    failures += Check(firstCycleSucceeded, "First NBD lifecycle succeeds");

    failures += Check(secondCycleSucceeded, "NBD device can be reopened after cleanup");

    return failures;
}

static int TestBlockConstructor()
{
    int failures = 0;
    bool succeeded = false;

    try
    {
        cloudonus::NBDCommunicator communicator("/dev/nbd0", BLOCKS_AMOUNT, BLOCK_SIZE_IN_BYTES);

        std::this_thread::sleep_for(std::chrono::seconds(1));

        succeeded = true;
    }
    catch (const std::exception& error_)
    {
        std::cerr << "[FAIL] Block constructor exception: " << error_.what() << std::endl;
    }

    failures += Check(succeeded, "Block-based constructor succeeds");

    return failures;
}

static int TestZeroBlockSize()
{
    int failures = 0;
    bool exceptionCaught = false;

    try
    {
        cloudonus::NBDCommunicator communicator("/dev/nbd0", BLOCKS_AMOUNT, 0);
    }
    catch (const std::invalid_argument&)
    {
        exceptionCaught = true;
    }
    catch (const std::exception&)
    {
    }

    failures += Check(exceptionCaught, "Zero block size throws invalid_argument");

    return failures;
}

static int TestSizeOverflow()
{
    int failures = 0;
    bool exceptionCaught = false;

    try
    {
        cloudonus::NBDCommunicator communicator("/dev/nbd0", std::numeric_limits<std::uint64_t>::max(),
                                           BLOCK_SIZE_IN_BYTES);
    }
    catch (const std::overflow_error&)
    {
        exceptionCaught = true;
    }
    catch (const std::exception&)
    {
    }

    failures += Check(exceptionCaught, "Device size overflow throws overflow_error");

    return failures;
}

static int TestInvalidDevicePath()
{
    int failures = 0;
    bool exceptionCaught = false;

    try
    {
        cloudonus::NBDCommunicator communicator("/dev/cloudonus_invalid_nbd_device",
                                           DEVICE_SIZE_IN_BYTES);
    }
    catch (const std::exception&)
    {
        exceptionCaught = true;
    }

    failures += Check(exceptionCaught, "Invalid NBD device path throws exception");

    return failures;
}

static int TestDisconnect()
{
    int failures = 0;
    bool constructionSucceeded = false;
    bool disconnectSucceeded = false;

    try
    {
        cloudonus::NBDCommunicator communicator("/dev/nbd0", DEVICE_SIZE_IN_BYTES);

        constructionSucceeded = true;

        disconnectSucceeded = cloudonus::DriverData::Status::SUCCESS == communicator.Disconnect();
    }
    catch (const std::exception& error_)
    {
        std::cerr << "[FAIL] Disconnect exception: " << error_.what() << std::endl;
    }

    failures += Check(constructionSucceeded, "NBD construction before disconnect succeeds");

    failures += Check(disconnectSucceeded, "Explicit NBD disconnect succeeds");

    return failures;
}