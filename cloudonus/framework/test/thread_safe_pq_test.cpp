//**********************************************
// Written by: Yanay Shem Tov
//
//**********************************************

#include <atomic>   // std::atomic
#include <chrono>   // std::chrono::milliseconds
#include <cstddef>  // std::size_t
#include <iostream> // std::cout, std::endl
#include <thread>   // std::thread, std::this_thread
#include <vector>   // std::vector

#include "thread_safe_pq.hpp" // ThreadSafePQ API

bool TestPopBlocksUntilPush();
bool TestFewPushesManyWaiters();
bool TestProducersConsumersMix();
bool TestPushAndPopInSameThread();
bool TestPriorityAfterConcurrentPush();

namespace
{
void JoinAll(std::vector<std::thread>& threads)
{
    for (std::size_t i = 0; i < threads.size(); ++i)
    {
        threads[i].join();
    }
}

void Settle()
{
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
}

// 'producers' threads push perProducer items each (the values 1..perProducer),
// 'consumers' threads pop an equal share of the total.
// Nothing may be lost or popped twice: count and sum must match.
bool RunScenario(int producers, int consumers, int perProducer)
{
    const int total = producers * perProducer;
    const int perConsumer = total / consumers;   // the caller makes it divisible

    cloudonus::ThreadSafePQ<int> pq;
    std::atomic<long> sum(0);
    std::atomic<int> count(0);
    std::vector<std::thread> threads;

    for (int i = 0; i < producers; ++i)
    {
        threads.emplace_back([&]
        {
            for (int j = 1; j <= perProducer; ++j)
            {
                pq.Push(j);
            }
        });
    }

    for (int i = 0; i < consumers; ++i)
    {
        threads.emplace_back([&]
        {
            for (int j = 0; j < perConsumer; ++j)
            {
                sum += pq.Pop();
                ++count;
            }
        });
    }

    JoinAll(threads);

    long expectedSum = static_cast<long>(producers) * perProducer * (perProducer + 1) / 2;

    return (total == count) && (expectedSum == sum) && pq.IsEmpty();
}
} // namespace

int main()
{
    bool result = true;

    result &= TestPopBlocksUntilPush();
    result &= TestFewPushesManyWaiters();
    result &= TestProducersConsumersMix();
    result &= TestPushAndPopInSameThread();
    result &= TestPriorityAfterConcurrentPush();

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

// Pop on an empty PQ must sleep, and wake up when Push arrives
bool TestPopBlocksUntilPush()
{
    cloudonus::ThreadSafePQ<int> pq;
    std::atomic<bool> returned(false);
    int value = 0;

    std::thread consumer([&]
    {
        value = pq.Pop();
        returned = true;
    });

    Settle();

    bool result = !returned;   // still sleeping inside Pop

    pq.Push(42);
    consumer.join();

    result &= returned && (42 == value);

    std::cout << (result ? "[PASS] " : "[FAIL] ") << "Pop Blocks Until Push" << std::endl;

    return result;
}

// 8 threads sleep in Pop. Each Push must wake exactly one of them:
// 3 pushes -> 3 threads return, the other 5 keep sleeping
bool TestFewPushesManyWaiters()
{
    const int WAITERS = 8;
    const int FIRST_BATCH = 3;

    cloudonus::ThreadSafePQ<int> pq;
    std::atomic<int> returned(0);
    std::vector<std::thread> waiters;

    for (int i = 0; i < WAITERS; ++i)
    {
        waiters.emplace_back([&]
        {
            pq.Pop();
            ++returned;
        });
    }

    Settle();

    bool result = (0 == returned);

    for (int i = 0; i < FIRST_BATCH; ++i)
    {
        pq.Push(i);
    }

    Settle();

    result &= (FIRST_BATCH == returned);   // exactly 3 woke up

    for (int i = FIRST_BATCH; i < WAITERS; ++i)
    {
        pq.Push(i);
    }

    JoinAll(waiters);

    result &= (WAITERS == returned) && pq.IsEmpty();

    std::cout << (result ? "[PASS] " : "[FAIL] ") << "Few Pushes Many Waiters" << std::endl;

    return result;
}

// Different numbers of pushing threads and popping threads
bool TestProducersConsumersMix()
{
    const int PER_PRODUCER = 6000;

    bool result = true;

    result &= RunScenario(1, 1, PER_PRODUCER);   // one to one
    result &= RunScenario(1, 4, PER_PRODUCER);   // one producer, many consumers
    result &= RunScenario(4, 1, PER_PRODUCER);   // many producers, one consumer
    result &= RunScenario(4, 4, PER_PRODUCER);   // many to many
    result &= RunScenario(3, 5, PER_PRODUCER);   // uneven numbers

    std::cout << (result ? "[PASS] " : "[FAIL] ") << "Producers Consumers Mix" << std::endl;

    return result;
}

// Every thread pushes and pops by itself, all at the same time.
// A thread pops only after its own push, so nobody can sleep forever
bool TestPushAndPopInSameThread()
{
    const int THREADS = 8;
    const int ROUNDS = 2000;

    cloudonus::ThreadSafePQ<int> pq;
    std::atomic<long> sum(0);
    std::vector<std::thread> threads;

    for (int i = 0; i < THREADS; ++i)
    {
        threads.emplace_back([&]
        {
            for (int r = 0; r < ROUNDS; ++r)
            {
                pq.Push(r);
                sum += pq.Pop();
            }
        });
    }

    JoinAll(threads);

    long expectedSum = static_cast<long>(THREADS) * ROUNDS * (ROUNDS - 1) / 2;

    bool result = (expectedSum == sum) && pq.IsEmpty();

    std::cout << (result ? "[PASS] " : "[FAIL] ") << "Push And Pop In Same Thread" << std::endl;

    return result;
}

// Many threads push at the same time, then the order must still be correct
bool TestPriorityAfterConcurrentPush()
{
    const int PRODUCERS = 4;
    const int PER_PRODUCER = 2000;
    const int TOTAL = PRODUCERS * PER_PRODUCER;

    cloudonus::ThreadSafePQ<int> pq;
    std::vector<std::thread> producers;

    for (int p = 0; p < PRODUCERS; ++p)
    {
        producers.emplace_back([&, p]
        {
            for (int i = 0; i < PER_PRODUCER; ++i)
            {
                pq.Push(p * PER_PRODUCER + i);   // unique values
            }
        });
    }

    JoinAll(producers);

    bool result = (TOTAL == static_cast<int>(pq.Size()));
    int previous = pq.Pop();

    for (int i = 1; i < TOTAL; ++i)
    {
        int current = pq.Pop();

        result &= (previous > current);   // strictly descending, values are unique
        previous = current;
    }

    result &= pq.IsEmpty();

    std::cout << (result ? "[PASS] " : "[FAIL] ") << "Priority After Concurrent Push" << std::endl;

    return result;
}
