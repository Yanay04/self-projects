//**********************************************
// Written by: Yanay Shem Tov
//
//**********************************************

#include <iostream> // std::cerr
#include <memory> // std::shared_ptr, std::make_shared
#include <string> // std::string

#include "factory.hpp" // Factory
#include "singleton.hpp" // Singleton

using namespace cloudonus;

using IntFactory = Factory<std::string, std::shared_ptr<int>, int>;

static int g_failures = 0;

static void Check(bool condition, const char* name)
{
    if (!condition)
    {
        std::cerr << "FAIL: " << name << std::endl;
        ++g_failures;
    }
}

static std::shared_ptr<int> MakeSame(int value)
{
    return std::make_shared<int>(value);
}

static std::shared_ptr<int> MakeDouble(int value)
{
    return std::make_shared<int>(value * 2);
}

int main(void)
{
    Singleton<Logger>::GetInstance()->SetLevel(Logger::Level::DEBUG);

    IntFactory& factory = *Singleton<IntFactory>::GetInstance();

    factory.Register("same", MakeSame);
    factory.Register("double", MakeDouble);

    Check(7 == *factory.Get("same", 7), "get registered key");
    Check(14 == *factory.Get("double", 7), "get second key");

    // re-registering a key replaces its creator
    factory.Register("same", MakeDouble);
    Check(14 == *factory.Get("same", 7), "overwrite creator");

    // Get on a removed or unknown key is UB, so it is not tested
    factory.Remove("same");
    factory.Remove("never_registered");
    Check(14 == *factory.Get("double", 7), "remove leaves other keys");

    if (0 != g_failures)
    {
        std::cerr << g_failures << " test(s) failed" << std::endl;
        return 1;
    }

    std::cout << "all tests passed" << std::endl;
    return 0;
}