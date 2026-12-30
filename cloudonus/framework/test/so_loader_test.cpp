//**********************************************
// Written by: Yanay Shem Tov
//**********************************************

#include <atomic>     // std::atomic
#include <exception>  // std::exception
#include <filesystem> // std::filesystem
#include <fstream>    // std::ofstream
#include <iostream>   // std::cout, std::endl
#include <string>     // std::string

#include "dir_monitor.hpp"    // DirEvent
#include "message_broker.hpp" // Dispatcher
#include "so_loader.hpp"      // SOLoader

namespace fs = std::filesystem;

// incremented / decremented by test_plugin.so
extern "C"
{
std::atomic<int> g_pluginLiveCount = 0;
}

bool TestLoadValid();
bool TestLoadSameTwice();
bool TestLoadMissingThrows();
bool TestLoadGarbageThrows();
bool TestEventAddedLoads();
bool TestEventRemovedUnloads();
bool TestEventNonSoIgnored();
bool TestEventRemovedUnknown();
bool TestDtorUnloadsAll();

int main()
{
    fs::create_directories("log");

    bool result = true;

    result &= TestLoadValid();
    result &= TestLoadSameTwice();
    result &= TestLoadMissingThrows();
    result &= TestLoadGarbageThrows();
    result &= TestEventAddedLoads();
    result &= TestEventRemovedUnloads();
    result &= TestEventNonSoIgnored();
    result &= TestEventRemovedUnknown();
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

// creates a fresh empty temp dir with a unique name
fs::path MakeTempDir(const std::string& name_)
{
    static int counter = 0;
    fs::path dir = fs::temp_directory_path() /
                   ("so_loader_test_" + name_ + "_" + std::to_string(++counter));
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

cloudonus::DirEvent Added(const fs::path& path_)
{
    return cloudonus::DirEvent{cloudonus::DirEvent::Type::ADDED, path_.string()};
}

cloudonus::DirEvent Removed(const fs::path& path_)
{
    return cloudonus::DirEvent{cloudonus::DirEvent::Type::REMOVED, path_.string()};
}

} // namespace

// ========== tests ==========
bool TestLoadValid()
{
    cloudonus::Dispatcher<cloudonus::DirEvent> dispatcher;
    fs::path dir = MakeTempDir("valid");
    fs::path so = CopyPlugin(dir, "a.so");
    bool result = false;

    {
        cloudonus::SOLoader loader(&dispatcher);
        loader.Load(so.string());

        result = (1 == g_pluginLiveCount);
    }

    fs::remove_all(dir);

    std::cout << (result ? "[PASS] " : "[FAIL] ") << "Load valid .so" << std::endl;

    return result;
}

bool TestLoadSameTwice()
{
    cloudonus::Dispatcher<cloudonus::DirEvent> dispatcher;
    fs::path dir = MakeTempDir("twice");
    fs::path so = CopyPlugin(dir, "a.so");
    bool result = false;

    {
        cloudonus::SOLoader loader(&dispatcher);
        loader.Load(so.string());
        loader.Load(so.string());

        result = (1 == g_pluginLiveCount);
    }

    // a single unload must bring it back to 0
    result = result && (0 == g_pluginLiveCount);

    fs::remove_all(dir);

    std::cout << (result ? "[PASS] " : "[FAIL] ") << "Load same path twice" << std::endl;

    return result;
}

bool TestLoadMissingThrows()
{
    cloudonus::Dispatcher<cloudonus::DirEvent> dispatcher;
    fs::path dir = MakeTempDir("missing");
    fs::path so = dir / "missing.so";
    bool result = false;

    {
        cloudonus::SOLoader loader(&dispatcher);

        try
        {
            loader.Load(so.string());
        }
        catch (const std::exception&)
        {
            result = true;
        }
    }

    fs::remove_all(dir);

    std::cout << (result ? "[PASS] " : "[FAIL] ") << "Load missing file throws" << std::endl;

    return result;
}

bool TestLoadGarbageThrows()
{
    cloudonus::Dispatcher<cloudonus::DirEvent> dispatcher;
    fs::path dir = MakeTempDir("garbage");
    fs::path so = dir / "x.so";
    {
        std::ofstream file(so);
        file << "this is not a shared object";
    }
    bool result = false;

    {
        cloudonus::SOLoader loader(&dispatcher);

        try
        {
            loader.Load(so.string());
        }
        catch (const std::exception&)
        {
            result = true;
        }
    }

    fs::remove_all(dir);

    std::cout << (result ? "[PASS] " : "[FAIL] ") << "Load garbage .so throws" << std::endl;

    return result;
}

bool TestEventAddedLoads()
{
    cloudonus::Dispatcher<cloudonus::DirEvent> dispatcher;
    fs::path dir = MakeTempDir("added");
    fs::path so = CopyPlugin(dir, "a.so");
    bool result = false;

    {
        cloudonus::SOLoader loader(&dispatcher);
        dispatcher.NotifyAll(Added(so));

        result = (1 == g_pluginLiveCount);
    }

    fs::remove_all(dir);

    std::cout << (result ? "[PASS] " : "[FAIL] ") << "ADDED event loads .so" << std::endl;

    return result;
}

bool TestEventRemovedUnloads()
{
    cloudonus::Dispatcher<cloudonus::DirEvent> dispatcher;
    fs::path dir = MakeTempDir("removed");
    fs::path so = CopyPlugin(dir, "a.so");
    bool result = false;

    {
        cloudonus::SOLoader loader(&dispatcher);
        dispatcher.NotifyAll(Added(so));
        result = (1 == g_pluginLiveCount);

        dispatcher.NotifyAll(Removed(so));
        result = result && (0 == g_pluginLiveCount);
    }

    fs::remove_all(dir);

    std::cout << (result ? "[PASS] " : "[FAIL] ") << "REMOVED event unloads .so" << std::endl;

    return result;
}

bool TestEventNonSoIgnored()
{
    cloudonus::Dispatcher<cloudonus::DirEvent> dispatcher;
    fs::path dir = MakeTempDir("non_so");
    // a real plugin, but not named .so - must be ignored by events
    fs::path notSo = CopyPlugin(dir, "a.txt");
    bool result = false;

    {
        cloudonus::SOLoader loader(&dispatcher);
        dispatcher.NotifyAll(Added(notSo));

        result = (0 == g_pluginLiveCount);
    }

    fs::remove_all(dir);

    std::cout << (result ? "[PASS] " : "[FAIL] ") << "ADDED event of non-.so ignored" << std::endl;

    return result;
}

bool TestEventRemovedUnknown()
{
    cloudonus::Dispatcher<cloudonus::DirEvent> dispatcher;
    fs::path dir = MakeTempDir("unknown");
    bool result = false;

    {
        cloudonus::SOLoader loader(&dispatcher);

        try
        {
            dispatcher.NotifyAll(Removed(dir / "never_loaded.so"));
            result = (0 == g_pluginLiveCount);
        }
        catch (...)
        {
            result = false;
        }
    }

    fs::remove_all(dir);

    std::cout << (result ? "[PASS] " : "[FAIL] ") << "REMOVED event of unknown path" << std::endl;

    return result;
}

bool TestDtorUnloadsAll()
{
    cloudonus::Dispatcher<cloudonus::DirEvent> dispatcher;
    fs::path dir = MakeTempDir("dtor");
    fs::path soA = CopyPlugin(dir, "a.so");
    fs::path soB = CopyPlugin(dir, "b.so");
    bool result = false;

    {
        cloudonus::SOLoader loader(&dispatcher);
        loader.Load(soA.string());
        dispatcher.NotifyAll(Added(soB));

        result = (2 == g_pluginLiveCount);
    }

    result = result && (0 == g_pluginLiveCount);

    fs::remove_all(dir);

    std::cout << (result ? "[PASS] " : "[FAIL] ") << "Dtor unloads all" << std::endl;

    return result;
}