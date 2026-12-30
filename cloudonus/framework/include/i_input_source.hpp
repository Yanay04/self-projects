//**********************************************
// Written by: Yanay Shem Tov
//
// Description: interface for a CPF input source: an fd the CPF waits on
//  and a function that turns one ready input into {Key, Args} for the Factory
//
//**********************************************

#ifndef CLOUDONUS_I_INPUT_SOURCE_HPP
#define CLOUDONUS_I_INPUT_SOURCE_HPP

#include <utility> // std::pair

namespace cloudonus
{

template <typename Key, typename Args>
class IInputSource
{
public:
    virtual ~IInputSource() = default;

    // The fd the CPF registers in its epoll (EPOLLIN).
    virtual int GetFd() const noexcept = 0;

    // Called when GetFd() is ready. Must consume the input (level-triggered
    // epoll) and return the key and args of the task to create.
    // An exception stops CPF::Run.
    virtual std::pair<Key, Args> ReceiveInput() = 0;
};

} // namespace cloudonus

#endif // CLOUDONUS_I_INPUT_SOURCE_HPP