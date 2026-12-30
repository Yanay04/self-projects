//**********************************************
// Written by: Yanay Shem Tov
//
// Description: One block-device request as it moves through the server:
//              operation, offset, length, data buffer, error code and the
//              handle that matches a reply to its request.
//
//**********************************************

#ifndef CLOUDONUS_DRIVER_DATA_HPP
#define CLOUDONUS_DRIVER_DATA_HPP

#include <cstdint> // std::uint32_t, std::uint64_t
#include <vector>  // std::vector

namespace cloudonus
{

class DriverData
{
public:
    enum class Status
    {
        SUCCESS = 0,
        FAILURE = 1
    };

    enum class OperationType
    {
        READ = 0,
        WRITE = 1,
        DISCONNECT = 2
    };

    explicit DriverData(std::uint32_t chunkLenInBytes_, std::uint64_t offsetInBytes_,
                        OperationType operation_, std::uint64_t handle_);

    ~DriverData() noexcept = default;

    DriverData(const DriverData& other_) = delete;
    DriverData& operator=(const DriverData& other_) = delete;

    std::vector<char>& GetChunk() noexcept;
    const std::vector<char>& GetChunk() const noexcept;

    OperationType GetOperation() const noexcept;

    std::uint64_t GetOffset() const noexcept;
    std::uint32_t GetLength() const noexcept;

    Status GetError() const noexcept;
    void SetError(Status error_) noexcept;

    std::uint64_t GetHandle() const noexcept;
    void SetHandle(std::uint64_t handle_) noexcept;

private:
    std::vector<char> m_chunk;

    OperationType m_operation;

    std::uint64_t m_offset;
    std::uint32_t m_len;

    Status m_error;
    std::uint64_t m_handle;
};

} // namespace cloudonus

#endif // CLOUDONUS_DRIVER_DATA_HPP
