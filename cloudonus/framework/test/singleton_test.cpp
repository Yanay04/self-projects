//**********************************************
// Written by: Yanay Shem Tov
//
//**********************************************

#include <atomic>   // std::atomic
#include <cassert>  // assert
#include <iostream> // std::cout
#include <thread>   // std::thread
#include <vector>   // std::vector

#include "singleton.hpp" // Singleton API

class TestObject
{
public:
    int GetValue() const 
    { 
        return m_value; 
    }

    // How many times the ctor really ran (should be exactly 1)
    static int Constructions() 
    { 
        return s_constructions.load(); 
    }

private:
    TestObject() : m_value(42) 
    {
         ++s_constructions; 
    }

    ~TestObject() {}

    int m_value;
    inline static std::atomic<int> s_constructions{ 0 };

    friend class cloudonus::Singleton<TestObject>;
};

int main()
{
    constexpr int THREAD_COUNT = 20;

    std::atomic<bool> go{ false };      // start barrier
    std::atomic<int> ready{ 0 };        // how many threads reached the barrier
    std::vector<std::thread> threads;
    std::vector<TestObject*> addresses(THREAD_COUNT, nullptr);

    for (int i = 0; i < THREAD_COUNT; ++i)
    {
        threads.emplace_back([&, i]()
        {
            ++ready;
            while (!go.load()) {}       // spin until everybody is released

            addresses[i] = cloudonus::Singleton<TestObject>::GetInstance();
        });
    }

    // Wait for all threads to be waiting, then release them together
    while (THREAD_COUNT != ready.load()) {}
    go.store(true);

    for (auto& thread : threads)
    {
        thread.join();
    }

    // 1. Every thread got the same pointer
    for (auto* address : addresses)
    {
        assert(nullptr != address);
        assert(address == addresses[0]);
    }

    // 2. The constructor ran exactly once
    assert(1 == TestObject::Constructions());

    // 3. Sequential calls return the same pointer
    TestObject* first = cloudonus::Singleton<TestObject>::GetInstance();
    TestObject* second = cloudonus::Singleton<TestObject>::GetInstance();
    assert(first == second);
    assert(first == addresses[0]);
    assert(42 == first->GetValue());

    std::cout << "PASS: " << THREAD_COUNT << " threads, same pointer, "
              << TestObject::Constructions() << " construction\n";

    return 0;
}

