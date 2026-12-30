//**********************************************
// Written by: Yanay Shem Tov
//
// Description: Storage that keeps all data in memory, in a buffer of fixed size.
//
//**********************************************

#ifndef CLOUDONUS_RAM_STORAGE_HPP
#define CLOUDONUS_RAM_STORAGE_HPP

#include <cstddef>      // std::size_t
#include <memory>       // std::shared_ptr
#include <shared_mutex> // std::shared_mutex
#include <vector>       // std::vector

#include "driver_data.hpp" // DriverData: DriverData::Status
#include "i_storage.hpp"   // IStorage

namespace cloudonus
{

class RamStorage final : public IStorage
{
public:
    explicit RamStorage(std::size_t storageCapacityInBytes_);

    ~RamStorage() noexcept override = default;

    RamStorage(const RamStorage& other_) = delete;
    RamStorage& operator=(const RamStorage& other_) = delete;

    // Thread safe: reads run in parallel, a write excludes everyone else.
    DriverData::Status Read(std::shared_ptr<DriverData> data_) override;
    DriverData::Status Write(std::shared_ptr<DriverData> data_) override;

private:
    std::vector<char> m_storage;
    std::shared_mutex m_mutex; // many readers or one writer on m_storage
};

} // namespace cloudonus

#endif // CLOUDONUS_RAM_STORAGE_HPP
