//**********************************************
// Written by: Yanay Shem Tov
//
//**********************************************

#include "i_storage.hpp" // Class IStorage

namespace cloudonus
{

IStorage::IStorage(std::size_t storageCapacityInBytes_)
    : m_storageCapacityInBytes(storageCapacityInBytes_)
{
}

} // namespace cloudonus