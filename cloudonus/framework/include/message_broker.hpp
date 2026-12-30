//  ***********************************************
//  * Written by: Yanay Shem Tov
//  *
//  * Description: message broker for pub/sub supporting 
//  *  generic event types callbacks
//  ***********************************************

#ifndef CLOUDONUS_MESSAGE_BROKER_HPP
#define CLOUDONUS_MESSAGE_BROKER_HPP

#include <vector> // std::vector

#include "logger.hpp" // loggger API, FunctionLog for logging

namespace cloudonus
{
template <typename EventType>
class ICallBack;

// Implicit Interface
// after register realloc of the pointer will result in UB
template <typename EventType>
class Dispatcher
{
public:
    explicit Dispatcher() = default;
    ~Dispatcher() noexcept;

    Dispatcher(const Dispatcher& other_) = delete;
    Dispatcher& operator=(const Dispatcher& other_) = delete;

    void NotifyAll(const EventType& event_);

private:
    void Register(ICallBack<EventType>* callback_);
    void UnRegister(ICallBack<EventType>* callback_);
    
    std::vector<ICallBack<EventType>*> m_callbacks;
    
    friend class ICallBack<EventType>;
};

template <typename EventType>
class ICallBack
{
public:
    explicit ICallBack(Dispatcher<EventType>* const dispatcher_);
    virtual ~ICallBack() noexcept;

    ICallBack(const ICallBack& other_) = delete;
    ICallBack& operator=(const ICallBack& other_) = delete;

private:
    //execute method
    virtual void Notify(const EventType& event_) = 0;
    virtual void NotifyDispatcherDeath() = 0;

    Dispatcher<EventType>* m_dispatcher;
    
    friend class Dispatcher<EventType>;
};

template <typename EventType, typename Subject>
class CallBack final : public ICallBack<EventType>
{
public:

    // ActionFunc and StopFunc must be public!
    using ActionFunc = void(Subject::*)(const EventType& event_);
    using StopFunc = void (Subject::*)();
    
    explicit CallBack(Dispatcher<EventType>* const dispatcher_,
                      Subject& subject_, ActionFunc actionToPreform_,
                      StopFunc stopAction_);
    ~CallBack() noexcept;   

    CallBack(const CallBack& other_) = delete;
    CallBack& operator=(const CallBack& other_) = delete;

private:
    void Notify(const EventType& event_) override;
    void NotifyDispatcherDeath() override;
    
    ActionFunc m_actionToPreform;
    StopFunc m_stopAction;
    Subject& m_subject;
};

// ========== Dispatcher ==========
template <typename EventType>
void Dispatcher<EventType>::NotifyAll(const EventType& event_)
{
    FunctionLog Log("Dispatcher");

    for (ICallBack<EventType>* callback : m_callbacks) 
    {
        callback->Notify(event_);
    }
}

template <typename EventType>
Dispatcher<EventType>::~Dispatcher() noexcept
{
    while (!m_callbacks.empty())
    {
        ICallBack<EventType>* cb = m_callbacks.back();
        m_callbacks.pop_back();

        cb->m_dispatcher = nullptr;
        cb->NotifyDispatcherDeath();
    }
}

template <typename EventType>
void Dispatcher<EventType>::Register(ICallBack<EventType>* callback_)
{
    FunctionLog Log("Dispatcher:: Register");

    m_callbacks.push_back(callback_);
}

template <typename EventType>
void Dispatcher<EventType>::UnRegister(ICallBack<EventType>* callback_)
{
    FunctionLog Log("Dispatcher:: UnRegister");

    std::erase(m_callbacks, callback_);
}

// ========== ICallBack ==========
template <typename EventType>
ICallBack<EventType>::ICallBack(Dispatcher<EventType>* const dispatcher_)
    : m_dispatcher(dispatcher_)
{
    FunctionLog Log("ICallBack");

    m_dispatcher->Register(this);
}

template <typename EventType>
ICallBack<EventType>::~ICallBack() noexcept
{
    if (nullptr != m_dispatcher)
    {
        m_dispatcher->UnRegister(this);
    }
}

// ========= CallBack ===========
template <typename EventType, typename Subject>
CallBack<EventType, Subject>::CallBack(Dispatcher<EventType>* const dispatcher_, Subject& subject_,
                                       ActionFunc actionToPreform_, StopFunc stopAction_)
                                       :   ICallBack<EventType>(dispatcher_)
                                            , m_actionToPreform(actionToPreform_)
                                            , m_stopAction(stopAction_) 
                                            , m_subject(subject_)
{
    FunctionLog Log("CallBack");
}

template <typename EventType, typename Subject>
CallBack<EventType, Subject>::~CallBack() noexcept
{
}

template <typename EventType, typename Subject>
void CallBack<EventType, Subject>::Notify(const EventType& event_)
{
    FunctionLog Log("CallBack:: Notify");

    (m_subject.*m_actionToPreform)(event_);
}

template <typename EventType, typename Subject>
void CallBack<EventType, Subject>::NotifyDispatcherDeath()
{
    FunctionLog Log("CallBack:: NotifyDispatcherDeath");

    (m_subject.*m_stopAction)();
}
} // namespace cloudonus

#endif // CLOUDONUS_MESSAGE_BROKER_HPP