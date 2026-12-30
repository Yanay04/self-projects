//**********************************************
// Written by: Yanay Shem Tov
//
// Description: Defines the abstract interface for receiving block-device requests and
// sending their replies through shared DriverData objects.
//
//**********************************************

#ifndef CLOUDONUS_I_DRIVER_COMMUNICATOR_HPP
#define CLOUDONUS_I_DRIVER_COMMUNICATOR_HPP

#include <memory> // std::shared_ptr

#include "driver_data.hpp" // DriverData

namespace cloudonus
{

class IDriverCommunicator
{
public:
    IDriverCommunicator() noexcept = default;

    virtual ~IDriverCommunicator() noexcept = default;

    IDriverCommunicator(const IDriverCommunicator& other_) = delete;
    IDriverCommunicator& operator=(const IDriverCommunicator& other_) = delete;

    virtual int GetFD() const noexcept = 0;
    virtual std::shared_ptr<DriverData> ReceiveRequest() = 0;
    virtual DriverData::Status SendReply(std::shared_ptr<DriverData> data_) = 0;
    virtual DriverData::Status Disconnect() noexcept = 0;
};

} // namespace cloudonus

#endif // CLOUDONUS_I_DRIVER_COMMUNICATOR_HPP
