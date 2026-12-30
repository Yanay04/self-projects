//  ***********************************************
//  * Written by: Yanay Shem Tov
//  *
//  * Description: Waitable PQ API for multi-threading usage
//  *
//  ***********************************************

#ifndef CLOUDONUS_THREAD_SAFE_PQ_HPP
#define CLOUDONUS_THREAD_SAFE_PQ_HPP

#include <functional> // std::less
#include <mutex> //std::mutex
#include <queue> //std::priority_queue
#include <cstddef> // std::size_t
#include <vector> // std::vector
#include <condition_variable> // std::condition_variable

namespace cloudonus
{

//Implicit interface:
//ObjectType must be be copyable
//ObjectType must support operator<

template <typename ObjectType,
            typename Container = std::vector<ObjectType>,
            typename Compare = std::less<typename Container::value_type>>
class ThreadSafePQ
{
public:
    explicit ThreadSafePQ(const Compare& compare = Compare());
    ~ThreadSafePQ() noexcept = default; 
    ThreadSafePQ(const ThreadSafePQ& other_ ) = delete; 
    ThreadSafePQ& operator=(const ThreadSafePQ& other_ ) = delete;

    void Push(const ObjectType& object_);    
    //Pop() on empty PQ blocks until an item is pushed
    ObjectType Pop();

    bool IsEmpty() const;
    std::size_t Size() const;
private:
    std::priority_queue<ObjectType, Container, Compare> m_pq;
    std::condition_variable m_blockUntilNotEmpty;
    mutable std::mutex m_mtx;
    
}; //class Thread_Safe_PQ

template <typename ObjectType, typename Container, typename Compare>
ThreadSafePQ<ObjectType, Container, Compare>::ThreadSafePQ(const Compare& compare)
    : m_pq(compare), m_blockUntilNotEmpty(), m_mtx()
{
}

template <typename ObjectType, typename Container, typename Compare>
void ThreadSafePQ<ObjectType, Container, Compare>::Push(const ObjectType& object_)
{
    {
        std::scoped_lock lock(m_mtx);
        m_pq.push(object_);
    }
    m_blockUntilNotEmpty.notify_one();
}

template <typename ObjectType, typename Container, typename Compare>
ObjectType ThreadSafePQ<ObjectType, Container, Compare>::Pop()
{
    std::unique_lock lock(m_mtx);
    m_blockUntilNotEmpty.wait(lock,[this] { return !m_pq.empty();});
    ObjectType topPriorityValue = m_pq.top();
    m_pq.pop();

    return topPriorityValue;
}

template <typename ObjectType, typename Container, typename Compare>
bool ThreadSafePQ<ObjectType, Container, Compare>::IsEmpty() const
{
    std::scoped_lock lock(m_mtx);

    return m_pq.empty();
}

template <typename ObjectType, typename Container, typename Compare>
std::size_t ThreadSafePQ<ObjectType, Container, Compare>::Size() const
{
    std::scoped_lock lock(m_mtx);

    return m_pq.size();
}

} // namespace cloudonus

#endif //CLOUDONUS_THREAD_SAFE_PQ_HPP