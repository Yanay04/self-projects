//**********************************************
// Written by: Yanay Shem Tov
//**********************************************

#include <chrono>       // std::chrono
#include <filesystem>   // std::filesystem
#include <fstream>      // std::ofstream
#include <functional>   // std::function
#include <iostream>     // std::cout, std::endl
#include <mutex>        // std::mutex, std::lock_guard
#include <stdexcept>    // std::logic_error
#include <string>       // std::string
#include <system_error> // std::system_error
#include <thread>       // std::this_thread
#include <vector>       // std::vector

#include "dir_monitor.hpp"    // DirMonitor, DirEvent
#include "message_broker.hpp" // Dispatcher, CallBack

namespace fs = std::filesystem;

bool TestCtorThrowsOnMissingDir();
bool TestCtorThrowsOnRegularFile();
bool TestWriteFileAdded();
bool TestDeleteFileRemoved();
bool TestMoveInAdded();
bool TestMoveOutRemoved();
bool TestSubDirNoEvent();
bool TestStopTwiceAndWithoutRun();
bool TestRunAfterStopThrows();
bool TestDestroyRunningMonitor();

int main()
{
    fs::create_directories("log");

    bool result = true;

    result &= TestCtorThrowsOnMissingDir();
    result &= TestCtorThrowsOnRegularFile();
    result &= TestWriteFileAdded();
    result &= TestDeleteFileRemoved();
    result &= TestMoveInAdded();
    result &= TestMoveOutRemoved();
    result &= TestSubDirNoEvent();
    result &= TestStopTwiceAndWithoutRun();
    result &= TestRunAfterStopThrows();
    result &= TestDestroyRunningMonitor();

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

// creates a fresh empty temp dir with a unique name
fs::path MakeTempDir(const std::string& name_)
{
    static int counter = 0;
    fs::path dir = fs::temp_directory_path() /
                   ("dir_monitor_test_" + name_ + "_" + std::to_string(++counter));
    fs::remove_all(dir);
    fs::create_directories(dir);

    return dir;
}

void WriteFile(const fs::path& path_)
{
    std::ofstream file(path_);
    file << "data";
}

// subscribes to the dispatcher and records every event it gets
class EventRecorder
{
public:
    explicit EventRecorder(cloudonus::Dispatcher<cloudonus::DirEvent>* dispatcher_)
        : m_callback(dispatcher_, *this, &EventRecorder::OnEvent,
                     &EventRecorder::OnDeath)
    {
    }

    std::vector<cloudonus::DirEvent> GetEvents()
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        return m_events;
    }

    std::size_t Count()
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        return m_events.size();
    }

private:
    void OnEvent(const cloudonus::DirEvent& event_)
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_events.push_back(event_);
    }

    void OnDeath()
    {
    }

    std::mutex m_mutex;
    std::vector<cloudonus::DirEvent> m_events;
    cloudonus::CallBack<cloudonus::DirEvent, EventRecorder> m_callback;
};

bool IsEvent(const cloudonus::DirEvent& event_, cloudonus::DirEvent::Type type_,
             const fs::path& path_)
{
    return (type_ == event_.m_type) && (path_.string() == event_.m_path);
}

} // namespace

// ========== tests ==========
bool TestCtorThrowsOnMissingDir()
{
    fs::path dir = MakeTempDir("missing");
    fs::path missing = dir / "no_such_dir";

    bool result = false;

    try
    {
        cloudonus::DirMonitor monitor(missing.string());
    }
    catch (const std::system_error&)
    {
        result = true;
    }

    fs::remove_all(dir);

    std::cout << (result ? "[PASS] " : "[FAIL] ") << "Ctor throws on missing dir" << std::endl;

    return result;
}

bool TestCtorThrowsOnRegularFile()
{
    fs::path dir = MakeTempDir("regular");
    fs::path file = dir / "file.txt";
    WriteFile(file);

    bool result = false;

    try
    {
        cloudonus::DirMonitor monitor(file.string());
    }
    catch (const std::system_error&)
    {
        result = true;
    }

    fs::remove_all(dir);

    std::cout << (result ? "[PASS] " : "[FAIL] ") << "Ctor throws on regular file" << std::endl;

    return result;
}

bool TestWriteFileAdded()
{
    fs::path dir = MakeTempDir("added");
    fs::path file = dir / "a.txt";
    bool result = false;

    {
        cloudonus::DirMonitor monitor(dir.string());
        EventRecorder recorder(monitor.GetDispatcher());
        monitor.Run();

        WriteFile(file);

        result = WaitFor([&recorder]() { return 1 <= recorder.Count(); });
        std::vector<cloudonus::DirEvent> events = recorder.GetEvents();
        result = result && (1 == events.size()) &&
                 IsEvent(events[0], cloudonus::DirEvent::Type::ADDED, file);

        monitor.Stop();
    }

    fs::remove_all(dir);

    std::cout << (result ? "[PASS] " : "[FAIL] ") << "Write file -> one ADDED" << std::endl;

    return result;
}

bool TestDeleteFileRemoved()
{
    fs::path dir = MakeTempDir("removed");
    fs::path file = dir / "a.txt";
    WriteFile(file); // before Run - no event expected for it
    bool result = false;

    {
        cloudonus::DirMonitor monitor(dir.string());
        EventRecorder recorder(monitor.GetDispatcher());
        monitor.Run();

        fs::remove(file);

        result = WaitFor([&recorder]() { return 1 <= recorder.Count(); });
        std::vector<cloudonus::DirEvent> events = recorder.GetEvents();
        result = result && (1 == events.size()) &&
                 IsEvent(events[0], cloudonus::DirEvent::Type::REMOVED, file);

        monitor.Stop();
    }

    fs::remove_all(dir);

    std::cout << (result ? "[PASS] " : "[FAIL] ") << "Delete file -> REMOVED" << std::endl;

    return result;
}

bool TestMoveInAdded()
{
    fs::path dir = MakeTempDir("move_in");
    fs::path other = MakeTempDir("move_in_src");
    fs::path src = other / "a.txt";
    fs::path dest = dir / "a.txt";
    WriteFile(src);
    bool result = false;

    {
        cloudonus::DirMonitor monitor(dir.string());
        EventRecorder recorder(monitor.GetDispatcher());
        monitor.Run();

        fs::rename(src, dest);

        result = WaitFor([&recorder]() { return 1 <= recorder.Count(); });
        std::vector<cloudonus::DirEvent> events = recorder.GetEvents();
        result = result && (1 == events.size()) &&
                 IsEvent(events[0], cloudonus::DirEvent::Type::ADDED, dest);

        monitor.Stop();
    }

    fs::remove_all(dir);
    fs::remove_all(other);

    std::cout << (result ? "[PASS] " : "[FAIL] ") << "Move file in -> ADDED" << std::endl;

    return result;
}

bool TestMoveOutRemoved()
{
    fs::path dir = MakeTempDir("move_out");
    fs::path other = MakeTempDir("move_out_dest");
    fs::path src = dir / "a.txt";
    fs::path dest = other / "a.txt";
    WriteFile(src);
    bool result = false;

    {
        cloudonus::DirMonitor monitor(dir.string());
        EventRecorder recorder(monitor.GetDispatcher());
        monitor.Run();

        fs::rename(src, dest);

        result = WaitFor([&recorder]() { return 1 <= recorder.Count(); });
        std::vector<cloudonus::DirEvent> events = recorder.GetEvents();
        result = result && (1 == events.size()) &&
                 IsEvent(events[0], cloudonus::DirEvent::Type::REMOVED, src);

        monitor.Stop();
    }

    fs::remove_all(dir);
    fs::remove_all(other);

    std::cout << (result ? "[PASS] " : "[FAIL] ") << "Move file out -> REMOVED" << std::endl;

    return result;
}

bool TestSubDirNoEvent()
{
    fs::path dir = MakeTempDir("subdir");
    bool result = false;

    {
        cloudonus::DirMonitor monitor(dir.string());
        EventRecorder recorder(monitor.GetDispatcher());
        monitor.Run();

        fs::create_directory(dir / "sub");
        fs::remove(dir / "sub");

        // negative check: give the monitor time, then expect nothing
        std::this_thread::sleep_for(std::chrono::seconds(4));
        result = (0 == recorder.Count());

        monitor.Stop();
    }

    fs::remove_all(dir);

    std::cout << (result ? "[PASS] " : "[FAIL] ") << "mkdir / rmdir sub-dir -> no event" << std::endl;

    return result;
}

bool TestStopTwiceAndWithoutRun()
{
    fs::path dir = MakeTempDir("stop");

    {
        cloudonus::DirMonitor notRunning(dir.string());
        notRunning.Stop();

        cloudonus::DirMonitor running(dir.string());
        running.Run();
        running.Stop();
        running.Stop();
    }

    fs::remove_all(dir);

    // reaching here (no crash, no hang) is the pass condition
    bool result = true;

    std::cout << (result ? "[PASS] " : "[FAIL] ") << "Stop twice / Stop without Run" << std::endl;

    return result;
}

bool TestRunAfterStopThrows()
{
    fs::path dir = MakeTempDir("run_after_stop");
    bool result = false;

    {
        cloudonus::DirMonitor monitor(dir.string());
        monitor.Run();
        monitor.Stop();

        try
        {
            monitor.Run();
        }
        catch (const std::logic_error&)
        {
            result = true;
        }
    }

    fs::remove_all(dir);

    std::cout << (result ? "[PASS] " : "[FAIL] ") << "Run after Stop throws logic_error" << std::endl;

    return result;
}

bool TestDestroyRunningMonitor()
{
    fs::path dir = MakeTempDir("destroy");

    {
        cloudonus::DirMonitor monitor(dir.string());
        monitor.Run();
    } // dtor must stop and join without hanging

    fs::remove_all(dir);

    bool result = true;

    std::cout << (result ? "[PASS] " : "[FAIL] ") << "Destroy running monitor returns" << std::endl;

    return result;
}
