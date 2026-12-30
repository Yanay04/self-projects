//**********************************************
// Written by: Yanay Shem Tov
//
// Description: Provides a final Network Block Device implementation of the driver
// communication interface and owns the related socket and device resources.
//
//
//**********************************************

#ifndef CLOUDONUS_NBD_COMMUNICATOR_HPP
#define CLOUDONUS_NBD_COMMUNICATOR_HPP

#include <atomic>  // std::atomic
#include <cstddef> // std::size_t
#include <cstdint> // std::uint32_t, std::uint64_t
#include <memory>  // std::shared_ptr
#include <mutex>   // std::mutex
#include <string>  // std::string
#include <thread>  // std::thread

#include "fd_closer.hpp"             // FDCloser: owns the socket and device fds
#include "i_driver_communicator.hpp" // IDriverCommunicator: base interface

namespace cloudonus
{

class NBDCommunicator final : public IDriverCommunicator
{
public:
    explicit NBDCommunicator(const std::string& devicePath_,
                             std::size_t deviceSizeInBytes_);

    NBDCommunicator(const std::string& devicePath_,
                    std::uint64_t blocksAmount_,
                    std::uint32_t blockSizeInBytes_);

    ~NBDCommunicator() noexcept;

    NBDCommunicator(const NBDCommunicator& other_) = delete;
    NBDCommunicator& operator=(const NBDCommunicator& other_) = delete;

    int GetFD() const noexcept override;

    std::shared_ptr<DriverData> ReceiveRequest() override;
    DriverData::Status SendReply(std::shared_ptr<DriverData> data_) override;
    DriverData::Status Disconnect() noexcept override;

private:
    void RunNBDDoIt() noexcept;

    FDCloser m_socket;
    FDCloser m_deviceFd;

    std::mutex m_replyMutex;
    std::atomic<int> m_doItErrno;
    std::thread m_nbdDoItThread;
};

} // namespace cloudonus

#endif // CLOUDONUS_NBD_COMMUNICATOR_HPP
