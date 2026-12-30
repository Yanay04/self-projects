//**********************************************
// Written by: Yanay Shem Tov
//
//**********************************************

#include <algorithm>    // std::copy_n()
#include <mutex>        // std::unique_lock
#include <shared_mutex> // std::shared_lock

#include "ram_storage.hpp" // Class RamStorage

namespace cloudonus
{

namespace detail
{
static bool IsInRange(std::size_t capacityInBytes_, const std::shared_ptr<DriverData>& data_) noexcept;

} // namespace detail

RamStorage::RamStorage(std::size_t storageCapacityInBytes_)
    : IStorage(storageCapacityInBytes_), m_storage(storageCapacityInBytes_)
{
}

DriverData::Status RamStorage::Read(std::shared_ptr<DriverData> data_)
{
    if (false == detail::IsInRange(m_storage.size(), data_))
    {
        return DriverData::Status::FAILURE;
    }

    // m_storage never changes size, so the range check needs no lock
    std::shared_lock<std::shared_mutex> lock(m_mutex);

    std::copy_n(m_storage.begin() + data_->GetOffset()
            ,data_->GetLength(), data_->GetChunk().begin());

    return DriverData::Status::SUCCESS;
}

DriverData::Status RamStorage::Write(std::shared_ptr<DriverData> data_)
{
    if (false == detail::IsInRange(m_storage.size(), data_))
    {
        return DriverData::Status::FAILURE;
    }

    std::unique_lock<std::shared_mutex> lock(m_mutex);

    std::copy_n(data_->GetChunk().begin(),
            data_->GetLength(), m_storage.begin() + data_->GetOffset());

    return DriverData::Status::SUCCESS;
}

static bool detail::IsInRange(std::size_t capacityInBytes_,
                      const std::shared_ptr<DriverData>& data_) noexcept
{
    return (nullptr != data_ &&
            data_->GetOffset() <= capacityInBytes_ &&
            data_->GetLength() <= capacityInBytes_ - data_->GetOffset());
}

} // namespace cloudonus
