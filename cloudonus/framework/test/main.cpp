#include <iostream> // std::cout

#include "x.hpp" // X

#ifdef EXPLICIT_LINK
#include <dlfcn.h> // dlopen, dlsym, dlclose
#else
#endif

extern "C" void Foo();

int main()
{
    std::cout << "main: ";
    cloudonus::Singleton<cloudonus::X>::GetInstance()->Print();

#ifdef EXPLICIT_LINK
    void* handle = dlopen("./libfoo.so", RTLD_LAZY);
    if (nullptr == handle)
    {
        std::cerr << dlerror() << '\n';
        return 1;
    }

    void (*foo)() = reinterpret_cast<void (*)()>(dlsym(handle, "Foo"));
    if (nullptr == foo)
    {
        std::cerr << dlerror() << '\n';
        return 1;
    }

    foo();
    dlclose(handle);
#else
    Foo();
#endif

    return 0;
}