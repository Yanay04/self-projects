//**********************************************
// Written by: Yanay Shem Tov
//
// Description: tiny test plugin for so_loader_test and
//  plug_and_play_test. A global object increments the test
//  program's live counter when the .so is loaded and decrements
//  it when the .so is unloaded (dlclose).
//**********************************************

#include <atomic> // std::atomic

// defined in the test program (linked with -rdynamic)
extern "C" std::atomic<int> g_pluginLiveCount;

namespace
{

class LiveCounter
{
public:
    LiveCounter()
    {
        ++g_pluginLiveCount;
    }

    ~LiveCounter()
    {
        --g_pluginLiveCount;
    }
};

LiveCounter g_liveCounter;

} // namespace