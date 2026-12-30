//**********************************************
// Written by: Yanay Shem Tov
//
//**********************************************

#include "driver_data.hpp" // Class DriverData

namespace cloudonus
{

DriverData::DriverData(std::uint32_t chunkLenInBytes_, std::uint64_t offsetInBytes_,
                       OperationType operation_, std::uint64_t handle_)
    : m_chunk(chunkLenInBytes_), m_operation(operation_), m_offset(offsetInBytes_)
    ,  m_len(chunkLenInBytes_), m_error(Status::SUCCESS), m_handle(handle_)
{
}

std::vector<char>&  DriverData::GetChunk() noexcept
{
    return m_chunk;
}

const std::vector<char>&  DriverData::GetChunk() const noexcept
{
    return m_chunk;
}

DriverData::OperationType DriverData::GetOperation() const noexcept
{
    return m_operation;
}

std::uint64_t DriverData::GetOffset() const noexcept
{
    return m_offset;
}

std::uint32_t DriverData::GetLength() const noexcept
{
    return m_len;
}

DriverData::Status DriverData::GetError() const noexcept
{
    return m_error;
}

std::uint64_t DriverData::GetHandle() const noexcept
{
    return m_handle;
}

void DriverData::SetError(Status error_) noexcept
{
    m_error = error_;
}

void DriverData::SetHandle(std::uint64_t handle_) noexcept
{
    m_handle = handle_;
}

} // namespace cloudonus
