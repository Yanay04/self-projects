//**********************************************
// Written by: Yanay Shem Tov
//
// Description: 
//
//**********************************************

#ifndef CLOUDONUS_X_HPP
#define CLOUDONUS_X_HPP

#include <iostream>

#include "singleton.hpp"

namespace cloudonus
{
class X
{
public:
    void Print() const
    {
        std::cout << "X address: " << this << '\n';
    }

private:
    X() = default;
    ~X() = default;

    friend class cloudonus::Singleton<X>;
};

} // namespace cloudonus

#endif // X_HPP