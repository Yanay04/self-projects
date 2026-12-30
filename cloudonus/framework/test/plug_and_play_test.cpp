//**********************************************
// Written by: Yanay Shem Tov
//**********************************************

#include <atomic>     // std::atomic
#include <chrono>     // std::chrono
#include <exception>  // std::exception
#include <filesystem> // std::filesystem
#include <fstream>    // std::ofstream
#include <functional> // std::function
#include <iostream>   // std::cout, std::endl
#include <string>     // std::string
#include <thread>     // std::this_thread

#include "plug_and_play.hpp" // PlugAndPlay

namespace fs = std::filesystem;

// incremented / decremented by test_plugin.so (also from the monitor thread)
extern "C"
{
std::atomic<int> g_pluginLiveCount = 0;
}

bool TestCtorThrowsOnMissingDir();
bool TestLoadsExistingAtCtor();
bool TestCopyInLoads();
bool TestRenameInLoads();
bool TestRemoveUnloads();
bool TestNonSoIgnored();
bool TestBadSoDoesNotStopGood();
bool TestDtorUnloadsAll();

int main()
{
    fs::create_directories("log");

    bool result = true;

    result &= TestCtorThrowsOnMissingDir();
    result &= TestLoadsExistingAtCtor();
    result &= TestCopyInLoads();
    result &= TestRenameInLoads();
    result &= TestRemoveUnloads();
    result &= TestNonSoIgnored();
    result &= TestBadSoDoesNotStopGood();
    result &= TestDtorUnloadsAll();

    std::cout << std::endl;

    if (result)
    {
        std::cout << "[PASS] All tests passed" << std::endl;
    }
    else
    {
        std::cout << "[FAIL] Some tests failed" << std::endl;
    }

    return !result;
}

// ========== helpers ==========
namespace
{

const fs::path PLUGIN = "test_plugin.so";

// polls cond_ every 10 ms until it is true or the timeout passes
bool WaitFor(const std::function<bool()>& cond_,
             std::chrono::milliseconds timeout_ = std::chrono::milliseconds(2000))
{
    auto deadline = std::chrono::steady_clock::now() + timeout_;

    while (std::chrono::steady_clock::now() < deadline)
    {
        if (cond_())
        {
            return true;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }

    return cond_();
}

bool WaitForCount(int expected_)
{
    return WaitFor([expected_]() { return expected_ == g_pluginLiveCount; });
}

// creates a fresh empty temp dir with a unique name
fs::path MakeTempDir(const std::string& name_)
{
    static int counter = 0;
    fs::path dir = fs::temp_directory_path() /
                   ("plug_and_play_test_" + name_ + "_" + std::to_string(++counter));
    fs::remove_all(dir);
    fs::create_directories(dir);

    return dir;
}

// copies the test plugin into dir_ under name_, returns the full path
fs::path CopyPlugin(const fs::path& dir_, const std::string& name_)
{
    fs::path dest = dir_ / name_;
    fs::copy_file(PLUGIN, dest, fs::copy_options::overwrite_existing);

    return dest;
}

} // namespace

// ========== tests ==========
bool TestCtorThrowsOnMissingDir()
{
    fs::path dir = MakeTempDir("missing");
    bool result = false;

    try
    {
        cloudonus::PlugAndPlay pnp((dir / "no_such_dir").string());
    }
    catch (const std::exception&)
    {
        result = true;
    }

    fs::remove_all(dir);

    std::cout << (result ? "[PASS] " : "[FAIL] ") << "Ctor throws on missing dir" << std::endl;

    return result;
}

bool TestLoadsExistingAtCtor()
{
    fs::path dir = MakeTempDir("existing");
    CopyPlugin(dir, "a.so");
    bool result = false;

    {
        cloudonus::PlugAndPlay pnp(dir.string());

        result = (1 == g_pluginLiveCount);
    }

    fs::remove_all(dir);

    std::cout << (result ? "[PASS] " : "[FAIL] ") << "Loads .so already in dir at ctor" << std::endl;

    return result;
}

bool TestCopyInLoads()
{
    fs::path dir = MakeTempDir("copy_in");
    bool result = false;

    {
        cloudonus::PlugAndPlay pnp(dir.string());

        CopyPlugin(dir, "a.so"); // copied directly into the dir

        result = WaitForCount(1);
    }

    fs::remove_all(dir);

    std::cout << (result ? "[PASS] " : "[FAIL] ") << "Copy .so in at runtime loads it" << std::endl;

    return result;
}

bool TestRenameInLoads()
{
    fs::path dir = MakeTempDir("rename_in");
    fs::path staging = MakeTempDir("rename_in_staging");
    fs::path src = CopyPlugin(staging, "a.so");
    bool result = false;

    {
        cloudonus::PlugAndPlay pnp(dir.string());

        fs::rename(src, dir / "a.so");

        result = WaitForCount(1);
    }

    fs::remove_all(dir);
    fs::remove_all(staging);

    std::cout << (result ? "[PASS] " : "[FAIL] ") << "Rename .so in at runtime loads it" << std::endl;

    return result;
}

bool TestRemoveUnloads()
{
    fs::path dir = MakeTempDir("remove");
    fs::path so = CopyPlugin(dir, "a.so");
    bool result = false;

    {
        cloudonus::PlugAndPlay pnp(dir.string());
        result = (1 == g_pluginLiveCount);

        fs::remove(so);

        result = result && WaitForCount(0);
    }

    fs::remove_all(dir);

    std::cout << (result ? "[PASS] " : "[FAIL] ") << "Remove .so at runtime unloads it" << std::endl;

    return result;
}

bool TestNonSoIgnored()
{
    fs::path dir = MakeTempDir("non_so");
    bool result = false;

    {
        cloudonus::PlugAndPlay pnp(dir.string());

        // a real plugin, but not named .so - must be ignored
        CopyPlugin(dir, "a.txt");

        // negative check: give the monitor time, then expect nothing
        std::this_thread::sleep_for(std::chrono::seconds(4));
        result = (0 == g_pluginLiveCount);
    }

    fs::remove_all(dir);

    std::cout << (result ? "[PASS] " : "[FAIL] ") << "Non-.so file ignored" << std::endl;

    return result;
}

bool TestBadSoDoesNotStopGood()
{
    fs::path dir = MakeTempDir("bad_so");
    {
        std::ofstream file(dir / "bad.so");
        file << "this is not a shared object";
    }
    CopyPlugin(dir, "good.so");
    bool result = false;

    try
    {
        cloudonus::PlugAndPlay pnp(dir.string());

        result = (1 == g_pluginLiveCount);
    }
    catch (...)
    {
        result = false;
    }

    fs::remove_all(dir);

    std::cout << (result ? "[PASS] " : "[FAIL] ") << "Bad .so does not stop good .so" << std::endl;

    return result;
}

bool TestDtorUnloadsAll()
{
    fs::path dir = MakeTempDir("dtor");
    CopyPlugin(dir, "a.so");
    bool result = false;

    {
        cloudonus::PlugAndPlay pnp(dir.string());

        CopyPlugin(dir, "b.so");

        result = WaitForCount(2);
    }

    result = result && (0 == g_pluginLiveCount);

    fs::remove_all(dir);

    std::cout << (result ? "[PASS] " : "[FAIL] ") << "Dtor unloads all" << std::endl;

    return result;
}
