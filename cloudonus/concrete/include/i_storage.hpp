//**********************************************
// Written by: Yanay Shem Tov
//
// Description: Defines the abstract interface for storage backends that process read and
// write requests through shared DriverData objects.
//
//**********************************************

#ifndef CLOUDONUS_I_STORAGE_HPP
#define CLOUDONUS_I_STORAGE_HPP

#include <cstddef> // std::size_t
#include <memory>  // std::shared_ptr

#include "driver_data.hpp" // DriverData

namespace cloudonus
{

class IStorage
{
public:
    explicit IStorage(std::size_t storageCapacityInBytes_);

    virtual ~IStorage() noexcept = default;

    IStorage(const IStorage& other_) = delete;
    IStorage& operator=(const IStorage& other_) = delete;

    virtual DriverData::Status Read(std::shared_ptr<DriverData> data_) = 0;
    virtual DriverData::Status Write(std::shared_ptr<DriverData> data_) = 0;

private:
    std::size_t m_storageCapacityInBytes;
};

} // namespace cloudonus

#endif // CLOUDONUS_I_STORAGE_HPP
