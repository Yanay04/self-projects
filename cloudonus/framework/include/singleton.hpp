/***********************************************
 * Written by: Yanay Shem Tov
 *
 * Description: Templatic Singleton Class, 
 * which supports Self Destruction 
 ***********************************************/

#ifndef CLOUDONUS_SINGLETON_HPP
#define CLOUDONUS_SINGLETON_HPP

#include <atomic> // std::atomic
#include <mutex> // std::mutex

namespace cloudonus
{

// T Implicit Interface:
// Non-constructable: Ctor is private 
// Declares Singleton<T> as friend of T
// Has default Ctor

template <typename T> 
class Singleton
{
public:
    static T* GetInstance();

private:
// ====== self destruction class =====
    class Destroyer
    {
    public:
        Destroyer() = default;
        ~Destroyer();
    }; // Class Destroyer

    explicit Singleton() = delete;
    ~Singleton() = delete;
    Singleton(const Singleton& other_) = delete;
    Singleton& operator=(const Singleton& other_) = delete;

    static std::atomic<T*> s_instance;
    static std::mutex s_mutex;

}; // Class Singleton

// =========== Implemantation ==============
template <typename T>
std::atomic<T*> Singleton<T>::s_instance(nullptr);

template <typename T>
std::mutex Singleton<T>::s_mutex;

template<typename T>
T* Singleton<T>::GetInstance()
{
    T* tmpInstance = s_instance.load(std::memory_order_acquire);
    
    if (nullptr == tmpInstance) 
    {
        std::lock_guard<std::mutex> lock(s_mutex);

        tmpInstance = s_instance.load(std::memory_order_relaxed);
        if (nullptr == tmpInstance) 
        {
            tmpInstance = new T();
            static Destroyer m_destory;
    
            s_instance.store(tmpInstance, std::memory_order_release);
        }
    }

    return tmpInstance;
}

// ========= Destroyer Implemantation ==========
template <typename T>
Singleton<T>::Destroyer::~Destroyer()
{
    delete Singleton<T>::s_instance.load();
}

} // namespace cloudonus

#endif // CLOUDONUS_SINGLETON_HPP
