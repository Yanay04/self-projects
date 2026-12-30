/*****************************
 * Written by: Yanay Shem Tov
 *****************************/

#include <sys/epoll.h>    // epoll_create1, epoll_ctl, epoll_wait, epoll_event,
                          // EPOLLIN, EPOLLHUP, EPOLLERR, EPOLL_CTL_ADD/DEL
#include <sys/signalfd.h> // signalfd, signalfd_siginfo, SFD_CLOEXEC
#include <unistd.h>       // read, isatty, STDIN_FILENO

#include <cerrno>       // errno, EIO
#include <csignal>      // sigset_t, sigemptyset, sigaddset, pthread_sigmask,
                        // SIGINT, SIGTERM, SIG_BLOCK
#include <cstddef>      // std::size_t
#include <exception>    // std::exception
#include <iostream>     // std::cerr, std::endl
#include <memory>       // std::unique_ptr, std::make_unique, std::shared_ptr
#include <string>       // std::string, std::stoul
#include <system_error> // std::system_error, std::generic_category

#include "driver_data.hpp"           // DriverData
#include "fd_closer.hpp"             // FDCloser
#include "i_driver_communicator.hpp" // IDriverCommunicator
#include "i_storage.hpp"             // IStorage
#include "nbd_communicator.hpp"      // NBDCommunicator
#include "ram_storage.hpp"           // RamStorage

static void AddToEpoll(int epollFd_, int fd_);
static sigset_t BlockSignals();

static bool HandleSignal(int signalFd_);
static bool HandleInput(int epollFd_, const struct epoll_event& event_);
static bool HandleNBD(cloudonus::IDriverCommunicator& communicator_,
                      cloudonus::IStorage& storage_);

int main(int argc, char* argv[])
{
    if (3 > argc)
    {
        return 1;
    }

    try
    {
        const sigset_t signalSet = BlockSignals();

        const std::string device = argv[1];
        const std::size_t sizeInMiB = std::stoul(argv[2]);
        const std::size_t sizeInBytes = sizeInMiB * 1024 * 1024;

        std::unique_ptr<cloudonus::IStorage> storage =
            std::make_unique<cloudonus::RamStorage>(sizeInBytes);
        std::unique_ptr<cloudonus::IDriverCommunicator> communicator =
            std::make_unique<cloudonus::NBDCommunicator>(device, sizeInBytes);

        cloudonus::FDCloser epollFd(epoll_create1(0));
        if (-1 == epollFd.Get())
        {
            throw std::system_error(errno, std::generic_category(),
                                    "epoll_create1 failed");
        }

        cloudonus::FDCloser signalFd(signalfd(-1, &signalSet, SFD_CLOEXEC));
        if (-1 == signalFd.Get())
        {
            throw std::system_error(errno, std::generic_category(),
                                    "signalfd failed");
        }

        AddToEpoll(epollFd.Get(), communicator->GetFD());
        AddToEpoll(epollFd.Get(), signalFd.Get());

        if (isatty(STDIN_FILENO))
        {
            AddToEpoll(epollFd.Get(), STDIN_FILENO);
        }

        struct epoll_event event = {};
        bool running = true;

        while (running)
        {
            const int countReady = epoll_wait(epollFd.Get(), &event, 1, -1);

            if (1 != countReady)
            {
                continue;
            }

            if (signalFd.Get() == event.data.fd)
            {
                running = HandleSignal(signalFd.Get());
            }
            else if (STDIN_FILENO == event.data.fd)
            {
                running = HandleInput(epollFd.Get(), event);
            }
            else
            {
                running = HandleNBD(*communicator, *storage);
            }
        }
    }
    catch (const std::exception& e)
    {
        std::cerr << "error: " << e.what() << std::endl;

        return 1;
    }

    return 0;
}

static void AddToEpoll(int epollFd_, int fd_)
{
    struct epoll_event event = {};
    event.events = EPOLLIN;
    event.data.fd = fd_;

    if (-1 == epoll_ctl(epollFd_, EPOLL_CTL_ADD, fd_, &event))
    {
        throw std::system_error(errno, std::generic_category(),
                                "epoll_ctl failed");
    }
}

static sigset_t BlockSignals()
{
    sigset_t signalSet;
    sigemptyset(&signalSet);
    sigaddset(&signalSet, SIGINT);
    sigaddset(&signalSet, SIGTERM);

    const int maskError = pthread_sigmask(SIG_BLOCK, &signalSet, nullptr);
    if (0 != maskError)
    {
        throw std::system_error(maskError, std::generic_category(),
                                "pthread_sigmask failed");
    }

    return signalSet;
}

static bool HandleSignal(int signalFd_)
{
    struct signalfd_siginfo signalInfo = {};

    const ssize_t bytesRead = read(signalFd_, &signalInfo, sizeof(signalInfo));

    return (static_cast<ssize_t>(sizeof(signalInfo)) != bytesRead);
}

static bool HandleInput(int epollFd_, const struct epoll_event& event_)
{
    char input = 0;

    if (1 == read(STDIN_FILENO, &input, 1))
    {
        return ('q' != input);
    }

    if (0 != (event_.events & (EPOLLHUP | EPOLLERR)))
    {
        epoll_ctl(epollFd_, EPOLL_CTL_DEL, STDIN_FILENO, nullptr);
    }

    return true;
}

static bool HandleNBD(cloudonus::IDriverCommunicator& communicator_,
                      cloudonus::IStorage& storage_)
{
    std::shared_ptr<cloudonus::DriverData> data = communicator_.ReceiveRequest();

    if (nullptr == data)
    {
        return false;
    }

    cloudonus::DriverData::Status status = cloudonus::DriverData::Status::SUCCESS;

    switch (data->GetOperation())
    {
        case cloudonus::DriverData::OperationType::READ:
        {
            status = storage_.Read(data);
            break;
        }
        case cloudonus::DriverData::OperationType::WRITE:
        {
            status = storage_.Write(data);
            break;
        }
        case cloudonus::DriverData::OperationType::DISCONNECT:
        {
            return false;
        }
    }

    data->SetError(status);

    return (cloudonus::DriverData::Status::SUCCESS == communicator_.SendReply(data));
}