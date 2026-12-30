//**********************************************
// Written by: Yanay Shem Tov
//
// Description: CPF input source over an NBD driver: reads one request and
//  wraps it, with the storage and the driver, in a DriverDataDecorator.
//
//**********************************************

#ifndef CLOUDONUS_NBD_INPUT_SOURCE_HPP
#define CLOUDONUS_NBD_INPUT_SOURCE_HPP

#include <memory>  // std::shared_ptr
#include <utility> // std::pair

#include "driver_data.hpp"    // DriverData::OperationType
#include "i_input_source.hpp" // IInputSource

namespace cloudonus
{

class DriverDataDecorator;
class IDriverCommunicator;
class IStorage;

class NBDInputSource
    : public IInputSource<DriverData::OperationType, std::shared_ptr<DriverDataDecorator>>
{
public:
    using Key = DriverData::OperationType;
    using Args = std::shared_ptr<DriverDataDecorator>;

    // Non-owning: storage_ and driver_ must outlive this source and the CPF.
    explicit NBDInputSource(IStorage& storage_, IDriverCommunicator& driver_);

    NBDInputSource(const NBDInputSource& other_) = delete;
    NBDInputSource& operator=(const NBDInputSource& other_) = delete;

    int GetFd() const noexcept override;

    // Reads one request from the driver.
    // Throws: std::runtime_error when the kernel disconnected (NBD_CMD_DISC),
    //         anything ReceiveRequest throws (broken stream).
    std::pair<Key, Args> ReceiveInput() override;

private:
    IStorage& m_storage;
    IDriverCommunicator& m_driver;
};

} // namespace cloudonus

#endif // CLOUDONUS_NBD_INPUT_SOURCE_HPP