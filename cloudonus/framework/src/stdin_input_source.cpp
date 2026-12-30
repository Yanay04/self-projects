//**********************************************
// Written by: Yanay Shem Tov
//
//**********************************************

#include <unistd.h> // read, STDIN_FILENO

#include "stdin_input_source.hpp" // StdinInputSource API

namespace cloudonus
{

int StdinInputSource::GetFd() const noexcept
{
    return STDIN_FILENO;
}

std::pair<StdinInputSource::Key, StdinInputSource::Args> StdinInputSource::ReceiveInput()
{
    char buffer[64];

    // drain it, or level-triggered epoll keeps reporting stdin as ready.
    // 0 (Ctrl+D) or -1 also mean "stop", so the result is not needed.
    static_cast<void>(read(STDIN_FILENO, buffer, sizeof(buffer)));

    return {Key::DISCONNECT, nullptr};
}

} // namespace cloudonus
