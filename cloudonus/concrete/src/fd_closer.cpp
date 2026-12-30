//**********************************************
// Written by: Yanay Shem Tov
//
//**********************************************

#include <unistd.h> // close

#include "fd_closer.hpp" // Class FDCloser

namespace cloudonus
{

FDCloser::FDCloser(int fd_) noexcept
    : m_fd(fd_)
{
}

FDCloser::~FDCloser() noexcept
{
    Reset();
}

int FDCloser::Get() const noexcept
{
    return m_fd;
}

void FDCloser::Reset(int fd_) noexcept
{
    if (-1 != m_fd)
    {
        close(m_fd);
    }

    m_fd = fd_;
}

} // namespace cloudonus
