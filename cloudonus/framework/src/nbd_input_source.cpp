//**********************************************
// Written by: Yanay Shem Tov
//
//**********************************************

#include <memory>    // std::shared_ptr, std::make_shared
#include <stdexcept> // std::runtime_error
#include <utility>   // std::move

#include "nbd_input_source.hpp"      // NBDInputSource API
#include "driver_data_decorator.hpp" // DriverDataDecorator
#include "i_driver_communicator.hpp" // IDriverCommunicator
#include "i_storage.hpp"             // IStorage

namespace cloudonus
{

NBDInputSource::NBDInputSource(IStorage& storage_, IDriverCommunicator& driver_)
    : m_storage(storage_), m_driver(driver_)
{
}

int NBDInputSource::GetFd() const noexcept
{
    return m_driver.GetFD();
}

std::pair<NBDInputSource::Key, NBDInputSource::Args> NBDInputSource::ReceiveInput()
{
    std::shared_ptr<DriverData> data = m_driver.ReceiveRequest();

    if (nullptr == data)
    {
        throw std::runtime_error("NBDInputSource: device disconnected");
    }

    const Key operation = data->GetOperation();

    return {operation,
            std::make_shared<DriverDataDecorator>(m_storage, m_driver, std::move(data))};
}

} // namespace cloudonus