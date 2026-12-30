//**********************************************
// Written by: Yanay Shem Tov
//
// Description: CPF input source over the terminal: any line (or Ctrl+D)
//  becomes a DISCONNECT request, which the StopTask turns into CPF::Stop.
//
//**********************************************

#ifndef CLOUDONUS_STDIN_INPUT_SOURCE_HPP
#define CLOUDONUS_STDIN_INPUT_SOURCE_HPP

#include <memory>  // std::shared_ptr
#include <utility> // std::pair

#include "driver_data.hpp"    // DriverData::OperationType
#include "i_input_source.hpp" // IInputSource

namespace cloudonus
{

class DriverDataDecorator;

class StdinInputSource
    : public IInputSource<DriverData::OperationType, std::shared_ptr<DriverDataDecorator>>
{
public:
    using Key = DriverData::OperationType;
    using Args = std::shared_ptr<DriverDataDecorator>;

    StdinInputSource() = default;

    StdinInputSource(const StdinInputSource& other_) = delete;
    StdinInputSource& operator=(const StdinInputSource& other_) = delete;

    int GetFd() const noexcept override;

    // Drains what was typed and returns {DISCONNECT, nullptr}.
    std::pair<Key, Args> ReceiveInput() override;
};

} // namespace cloudonus

#endif // CLOUDONUS_STDIN_INPUT_SOURCE_HPP
