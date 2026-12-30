//**********************************************
// Written by: Yanay Shem Tov
//
// Description: bundles one driver request with the storage and the driver
//  that serve it, so a CPF task gets everything in a single argument.
//
//**********************************************

#ifndef CLOUDONUS_DRIVER_DATA_DECORATOR_HPP
#define CLOUDONUS_DRIVER_DATA_DECORATOR_HPP

#include <memory> // std::shared_ptr

namespace cloudonus
{

class IStorage;
class IDriverCommunicator;
class DriverData;

class DriverDataDecorator
{
public:
    // Initializes the request data and its dependencies.
    // storage_ and driver_ are non-owning: they must outlive the decorator.
    // Throws: std::invalid_argument if data_ is nullptr.
    explicit DriverDataDecorator(IStorage& storage_, IDriverCommunicator& driver_,
                                 std::shared_ptr<DriverData> data_);

    ~DriverDataDecorator() noexcept;

    DriverDataDecorator(const DriverDataDecorator& other_) = delete;
    DriverDataDecorator& operator=(const DriverDataDecorator& other_) = delete;

    // Returns the storage interface.
    IStorage& GetStorage() const noexcept;

    // Returns the driver communication interface.
    IDriverCommunicator& GetDriver() const noexcept;

    // Returns the original driver request data.
    DriverData& GetData() const noexcept;

private:
    IStorage& m_storage;           // Non-owning
    IDriverCommunicator& m_driver; // Non-owning
    std::shared_ptr<DriverData> m_data;
};

} // namespace cloudonus

#endif // CLOUDONUS_DRIVER_DATA_DECORATOR_HPP
