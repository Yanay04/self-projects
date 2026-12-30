//**********************************************
// Written by: Yanay Shem Tov
//
//**********************************************
#include <arpa/inet.h>     // htonl, ntohl
#include <endian.h>        // be64toh
#include <fcntl.h>         // open, O_RDWR
#include <linux/nbd.h>     // nbd_request, nbd_reply, NBD commands and ioctls
#include <linux/types.h>   // __be32, __be64
#include <sys/ioctl.h>     // ioctl
#include <sys/socket.h>    // socketpair, send, shutdown, AF_UNIX, SOCK_STREAM,
                           // MSG_NOSIGNAL, SHUT_RDWR
#include <unistd.h>        // close, read

#include <cerrno>       // errno, EINTR
#include <csignal>      // sigset_t, sigfillset, pthread_sigmask, SIG_BLOCK
#include <cstdint>      // INT64_MAX
#include <cstring>      // std::memcpy
#include <exception>    // std::exception
#include <memory>       // std::make_shared
#include <new>          // std::bad_alloc
#include <stdexcept>    // std::runtime_error, std::invalid_argument,
                        // std::overflow_error
#include <system_error> // std::system_error, std::generic_category,
                        // std::system_category
#include <thread>       // std::thread

#include "nbd_communicator.hpp" // Class NBDCommunicator

namespace cloudonus
{

static const int USER_SPACE = 0;
static const int KERNEL_SPACE = 1;

namespace detail
{
std::uint64_t CalculateDeviceSizeInBytes(std::uint64_t blocksAmount_,
                                         std::uint32_t blockSizeInBytes_);
static std::size_t ReadAll(int fd_, char* buffer_, size_t count_);
static DriverData::Status WriteAll(int fd_, const char* buffer_, std::size_t count_);
} // namespace detail

NBDCommunicator::NBDCommunicator(const std::string& devicePath_,
                                 std::size_t deviceSizeInBytes_)
    : NBDCommunicator(devicePath_, deviceSizeInBytes_, 0)
{
}

NBDCommunicator::NBDCommunicator(const std::string& devicePath_,
                                 std::uint64_t blocksAmount_,
                                 std::uint32_t blockSizeInBytes_)
    : m_socket(), m_deviceFd(open(devicePath_.c_str(), O_RDWR)),
      m_doItErrno(0), m_nbdDoItThread()
{
    const std::uint64_t deviceSizeInBytes =
        detail::CalculateDeviceSizeInBytes(blocksAmount_, blockSizeInBytes_);

    if (-1 == m_deviceFd.Get())
    {
        throw std::system_error(errno, std::generic_category(),
                                "Failed to open NBD Device: " + devicePath_);
    }

    int sockpair[2] = {-1, -1};

    if (-1 == socketpair(AF_UNIX, SOCK_STREAM, 0, sockpair))
    {
        throw std::system_error(errno, std::generic_category(),
                                "Failed to create sockets");
    }

    FDCloser kernelSocket(sockpair[KERNEL_SPACE]);
    m_socket.Reset(sockpair[USER_SPACE]);

    if (0 != blockSizeInBytes_ &&
        -1 == ioctl(m_deviceFd.Get(), NBD_SET_BLKSIZE, blockSizeInBytes_))
    {
        throw std::system_error(errno, std::generic_category(),
                                "ioctl failed to set NBD block size");
    }

    if (-1 == ioctl(m_deviceFd.Get(), NBD_SET_SIZE, deviceSizeInBytes))
    {
        throw std::system_error(errno, std::generic_category(),
                                "ioctl failed to set NBD size");
    }

    if (-1 == ioctl(m_deviceFd.Get(), NBD_SET_FLAGS, 0))
    {
        throw std::system_error(errno, std::generic_category(),
                                "ioctl failed to set NBD flags");
    }

    if (-1 == ioctl(m_deviceFd.Get(), NBD_CLEAR_SOCK, kernelSocket.Get()))
    {
        throw std::system_error(errno, std::generic_category(),
                                "ioctl failed to clear NBD socket");
    }

    if (-1 == ioctl(m_deviceFd.Get(), NBD_SET_SOCK, kernelSocket.Get()))
    {
        throw std::system_error(errno, std::generic_category(),
                                "ioctl failed to set NBD socket");
    }

    try
    {
        m_nbdDoItThread = std::thread(&NBDCommunicator::RunNBDDoIt, this);
    }
    catch (const std::system_error& e)
    {
        throw std::system_error(e.code(), "NBDCommunicator failed to start NBD_DO_IT thread");
    }
    catch (const std::bad_alloc&)
    {
        throw;
    }
    catch (const std::exception& e)
    {
        throw;
    }
}

NBDCommunicator::~NBDCommunicator() noexcept
{
    if (m_nbdDoItThread.joinable())
    {
        Disconnect();
        ::shutdown(m_socket.Get(), SHUT_RDWR);
        m_nbdDoItThread.join();
    }
}

std::shared_ptr<DriverData> NBDCommunicator::ReceiveRequest()
{
    DriverData::OperationType operation;
    std::size_t readResult = 0;
    struct nbd_request request = {};

    readResult = detail::ReadAll(m_socket.Get(),
                                 reinterpret_cast<char*>(&request),
                                 sizeof(request));
    if (0 == readResult)
    {
        const int doItErrno = m_doItErrno.load();
        if (0 != doItErrno)
        {
            throw std::system_error(doItErrno, std::system_category(), "NBD_DO_IT failed");
        }

        return nullptr;
    }

    if (readResult < sizeof(request))
    {
        throw std::runtime_error("truncated NBD request header");
    }

    if (ntohl(request.magic) != NBD_REQUEST_MAGIC)
    {
        throw std::runtime_error("not an NBD protocol");
    }

    std::uint32_t requestType = ntohl(request.type);
    std::uint32_t requestLength = ntohl(request.len);
    std::uint64_t offsetToRead = be64toh(request.from);
    std::uint64_t handle = 0;
    std::memcpy(&handle, request.handle, sizeof(handle));

    switch (requestType)
    {
        case NBD_CMD_READ:
        {
            operation = DriverData::OperationType::READ;
            break;
        }
        case NBD_CMD_WRITE:
        {
            operation = DriverData::OperationType::WRITE;
            break;
        }
        case NBD_CMD_DISC:
        {
            operation = DriverData::OperationType::DISCONNECT;
            break;
        }
        default:
            throw std::runtime_error("unsupported requested type");
            break;
    }

    std::shared_ptr<DriverData> data =
        std::make_shared<DriverData>(requestLength, offsetToRead, operation,
                                     handle);

    if (operation == DriverData::OperationType::WRITE)
    {
        readResult = detail::ReadAll(m_socket.Get(), data->GetChunk().data(),
                                     requestLength);
        if (readResult != requestLength)
        {
            throw std::runtime_error("not succeed to complete the action");
        }
    }

    return data;
}

DriverData::Status NBDCommunicator::SendReply(std::shared_ptr<DriverData> data_)
{
    if (nullptr == data_)
    {
        return DriverData::Status::FAILURE;
    }

    struct nbd_reply reply = {};
    reply.magic = htonl(NBD_REPLY_MAGIC);
    reply.error = htonl(DriverData::Status::SUCCESS == data_->GetError() ? 0 : EIO);
    std::uint64_t handle = data_->GetHandle();
    std::memcpy(reply.handle, &handle, sizeof(handle));

    std::scoped_lock lock(m_replyMutex);

    const bool is_ServerhasDataToReturn =
        (DriverData::OperationType::READ == data_->GetOperation()) &&
        (DriverData::Status::SUCCESS == data_->GetError());

    if (DriverData::Status::FAILURE ==
        detail::WriteAll(m_socket.Get(), reinterpret_cast<char*>(&reply),
                         sizeof(reply)))
    {
        return DriverData::Status::FAILURE;
    }

    if (true == is_ServerhasDataToReturn)
    {
        if (DriverData::Status::FAILURE ==
            detail::WriteAll(m_socket.Get(), data_->GetChunk().data(),
                             data_->GetLength()))
        {
            return DriverData::Status::FAILURE;
        }
    }

    return DriverData::Status::SUCCESS;
}

DriverData::Status NBDCommunicator::Disconnect() noexcept
{
    if (-1 == ::ioctl(m_deviceFd.Get(), NBD_DISCONNECT))
    {
        return DriverData::Status::FAILURE;
    }

    return DriverData::Status::SUCCESS;
}

int NBDCommunicator::GetFD() const noexcept
{
    return m_socket.Get();
}

/* ========= Helpers =========== */

void NBDCommunicator::RunNBDDoIt() noexcept
{
    sigset_t allSignals;
    if (0 != ::sigfillset(&allSignals))
    {
        m_doItErrno = errno;
    }

    const int maskError = ::pthread_sigmask(SIG_BLOCK, &allSignals, nullptr);
    if (0 != maskError)
    {
        m_doItErrno = maskError;
    }
    else if (-1 == ::ioctl(m_deviceFd.Get(), NBD_DO_IT))
    {
        m_doItErrno = errno;
    }

    if (-1 == ::ioctl(m_deviceFd.Get(), NBD_CLEAR_SOCK))
    {
        m_doItErrno = errno;
    }

    ::shutdown(m_socket.Get(), SHUT_RDWR);
}

std::uint64_t detail::CalculateDeviceSizeInBytes(
    std::uint64_t blocksAmount_, std::uint32_t blockSizeInBytes_)
{
    if (0 == blocksAmount_)
    {
        throw std::invalid_argument(
            "0 can not be a valid argument for blocks");
    }

    if (0 == blockSizeInBytes_)
    {
        return blocksAmount_;
    }

    if (blocksAmount_ > INT64_MAX / blockSizeInBytes_)
    {
        throw std::overflow_error("the amount of blocks is above the permitted");
    }

    return blocksAmount_ * blockSizeInBytes_;
}

static std::size_t detail::ReadAll(int fd_, char* buffer_, size_t count_)
{
    size_t totalRead = 0;

    while (totalRead < count_)
    {
        const ssize_t bytesRead =
            ::read(fd_, buffer_ + totalRead, count_ - totalRead);
        if (0 == bytesRead)
        {
            break;
        }

        if (0 < bytesRead)
        {
            totalRead += bytesRead;
        }
        else if (EINTR != errno)
        {
            throw std::system_error(errno, std::generic_category(), "read from NBD socket failed");
        }
    }

    return totalRead;
}

static DriverData::Status detail::WriteAll(int fd_, const char* buffer_,
                                           std::size_t count_)
{
    size_t totalSent = 0;

    while (totalSent < count_)
    {
        const ssize_t bytesSent = ::send(fd_, buffer_ + totalSent, count_ - totalSent, MSG_NOSIGNAL);
        if (0 < bytesSent)
        {
            totalSent += bytesSent;
        }
        else if (0 == bytesSent || EINTR != errno)
        {
            return DriverData::Status::FAILURE;
        }
    }

    return DriverData::Status::SUCCESS;
}

} // namespace cloudonus
