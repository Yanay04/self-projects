//**********************************************
// Written by: Yanay Shem Tov
//
//**********************************************

#include <cerrno>       // errno
#include <csignal>      // sigset_t, sigemptyset, sigaddset, SIGINT, SIGTERM
#include <system_error> // std::system_error, std::system_category

#include <pthread.h>      // pthread_sigmask
#include <sys/signalfd.h> // signalfd, signalfd_siginfo, SFD_CLOEXEC
#include <unistd.h>       // read, close

#include "signal_input_source.hpp" // SignalInputSource API

namespace cloudonus
{

SignalInputSource::SignalInputSource() : m_fd(-1)
{
    sigset_t signals;
    sigemptyset(&signals);
    sigaddset(&signals, SIGINT);
    sigaddset(&signals, SIGTERM);

    // pthread_sigmask returns the error code, it does not set errno
    const int maskError = pthread_sigmask(SIG_BLOCK, &signals, nullptr);
    if (0 != maskError)
    {
        throw std::system_error(maskError, std::system_category(),
                                "SignalInputSource: pthread_sigmask");
    }

    m_fd = signalfd(-1, &signals, SFD_CLOEXEC);
    if (-1 == m_fd)
    {
        throw std::system_error(errno, std::system_category(), "SignalInputSource: signalfd");
    }
}

SignalInputSource::~SignalInputSource() noexcept
{
    close(m_fd);
}

int SignalInputSource::GetFd() const noexcept
{
    return m_fd;
}

std::pair<SignalInputSource::Key, SignalInputSource::Args> SignalInputSource::ReceiveInput()
{
    signalfd_siginfo info = {};

    // consume the signal, or the fd stays ready
    static_cast<void>(read(m_fd, &info, sizeof(info)));

    return {Key::DISCONNECT, nullptr};
}

} // namespace cloudonus
