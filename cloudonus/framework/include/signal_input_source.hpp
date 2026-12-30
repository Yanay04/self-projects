//**********************************************
// Written by: Yanay Shem Tov
//
// Description: CPF input source over SIGINT / SIGTERM (signalfd): Ctrl+C
//  becomes a DISCONNECT request, which the StopTask turns into CPF::Stop.
//
//**********************************************

#ifndef CLOUDONUS_SIGNAL_INPUT_SOURCE_HPP
#define CLOUDONUS_SIGNAL_INPUT_SOURCE_HPP

#include <memory>  // std::shared_ptr
#include <utility> // std::pair

#include "driver_data.hpp"    // DriverData::OperationType
#include "i_input_source.hpp" // IInputSource

namespace cloudonus
{

class DriverDataDecorator;

class SignalInputSource
    : public IInputSource<DriverData::OperationType, std::shared_ptr<DriverDataDecorator>>
{
public:
    using Key = DriverData::OperationType;
    using Args = std::shared_ptr<DriverDataDecorator>;

    // Blocks SIGINT and SIGTERM in the calling thread and opens a signalfd.
    // Must be constructed BEFORE any other thread exists
    SignalInputSource();

    ~SignalInputSource() noexcept;

    SignalInputSource(const SignalInputSource& other_) = delete;
    SignalInputSource& operator=(const SignalInputSource& other_) = delete;

    int GetFd() const noexcept override;

    // Consumes the signal and returns {DISCONNECT, nullptr}.
    std::pair<Key, Args> ReceiveInput() override;

private:
    int m_fd;
};

} // namespace cloudonus

#endif // CLOUDONUS_SIGNAL_INPUT_SOURCE_HPP
