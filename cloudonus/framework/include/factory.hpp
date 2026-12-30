//**********************************************
// Written by: Yanay Shem Tov
//
// Description: templatic Factory class supporting
//  Registry, Remove and Get Object Operations
//**********************************************

#ifndef CLOUDONUS_FACTORY_HPP
#define CLOUDONUS_FACTORY_HPP

#include <functional>    // std::function
#include <mutex>         // std::unique_lock
#include <shared_mutex>  // std::shared_mutex, std::shared_lock
#include <unordered_map> // std::unordered_map

#include "singleton.hpp" // singleton class
#include "logger.hpp"   // FunctionLog class for logging

namespace cloudonus
{

// Implicit interface:
// Key must support std::hash<Key> standart specilization
// creators must not call the Factory (called under its lock)

// UB if using Get with unregistered key
template <typename Key, typename Object, typename Args>
class Factory
{
public:
    // generated Dtor on purpose
    using CreateFunc = std::function<Object(Args)>;

    Factory(const Factory& other_) = delete;
    const Factory& operator=(const Factory& other_) = delete;

    void Register(Key key_, CreateFunc creator_);
    void Remove(Key key_);
    Object Get(Key key_, Args args_) const;

private:
    Factory() = default;

    std::unordered_map<Key, CreateFunc> m_registery;
    mutable std::shared_mutex m_mutex;
    
    friend class Singleton<Factory>;
};

template<typename Key, typename Object,typename Args>
void Factory<Key, Object, Args>::Register(Key key_, CreateFunc creator_)
{
    FunctionLog log("Factory::Register");

    std::unique_lock<std::shared_mutex> lock(m_mutex);
    m_registery[key_] = creator_;
}

template<typename Key, typename Object,typename Args>
void Factory<Key, Object, Args>::Remove(Key key_)
{
    FunctionLog log("Factory::Remove");

    std::unique_lock<std::shared_mutex> lock(m_mutex);
    m_registery.erase(key_);
}

template<typename Key, typename Object,typename Args>
Object Factory<Key, Object, Args>::Get(Key key_, Args args_) const
{
    FunctionLog log("Factory::Get");

    std::shared_lock<std::shared_mutex> lock(m_mutex);
    return m_registery.at(key_)(args_);
}

} // namespace cloudonus

#endif // CLOUDONUS_FACTORY_HPP
