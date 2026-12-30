//**********************************************
// Written by: Yanay Shem Tov
//
//**********************************************

#include <stdexcept> // std::invalid_argument

#include "driver_data_decorator.hpp" // DriverDataDecorator API
#include "logger.hpp"               // Logger API
#include "singleton.hpp"            // Singleton API

namespace cloudonus
{
DriverDataDecorator::DriverDataDecorator(IStorage& storage_,
                                         IDriverCommunicator& driver_,
                                         std::shared_ptr<DriverData> data_)
        : m_storage(storage_)
        , m_driver(driver_)
        , m_data(std::move(data_))
{
    FunctionLog log("Start");

    if (nullptr == m_data)
    {
        Logger* logger = Singleton<Logger>::GetInstance();
        logger->Log("Invalid Driver Data", Logger::Level::ERROR, true, __FILE__, __LINE__);

        throw std::invalid_argument("Invalid Driver Data");
    }
}

DriverDataDecorator::~DriverDataDecorator() noexcept
{
    FunctionLog log("End");
}

IStorage& DriverDataDecorator::GetStorage() const noexcept
{
    return m_storage;
}

IDriverCommunicator& DriverDataDecorator::GetDriver() const noexcept
{
    return m_driver;
}

DriverData& DriverDataDecorator::GetData() const noexcept
{
    return *m_data;
}

} // namespace cloudonus
