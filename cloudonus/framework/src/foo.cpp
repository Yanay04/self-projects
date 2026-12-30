//**********************************************
// Written by: Yanay Shem Tov
//
//**********************************************

#include <iostream> // std::cout

#include "x.hpp"   // X

extern "C" void Foo()
{
    cloudonus::X* x = cloudonus::Singleton<cloudonus::X>::GetInstance();

    std::cout << "Foo: ";
    x->Print();
}