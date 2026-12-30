//**********************************************
// Written by: Yanay Shem Tov
//
// Description: Provides a non-copyable RAII owner of a single file descriptor
// that closes it automatically when the owner is destroyed or reset.
//
//**********************************************

#ifndef CLOUDONUS_FD_CLOSER_HPP
#define CLOUDONUS_FD_CLOSER_HPP

namespace cloudonus
{

class FDCloser
{
public:
    explicit FDCloser(int fd_ = -1) noexcept;

    ~FDCloser() noexcept;

    FDCloser(const FDCloser& other_) = delete;
    FDCloser& operator=(const FDCloser& other_) = delete;

    int Get() const noexcept;

    // Closes the owned descriptor (if any) and takes ownership of fd_.
    void Reset(int fd_ = -1) noexcept;

private:
    int m_fd;
};

} // namespace cloudonus

#endif // CLOUDONUS_FD_CLOSER_HPP
