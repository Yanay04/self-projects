//**********************************************
// Written by: Yanay Shem Tov
//**********************************************

#include <exception>    // std::exception
#include <memory>       // std::shared_ptr
#include <new>          // std::bad_alloc
#include <string>       // std::string, std::to_string
#include <system_error> // std::system_error
#include <utility>      // std::move

#include "read_task.hpp"             // ReadTask API
#include "driver_data.hpp"           // DriverData
#include "driver_data_decorator.hpp" // DriverDataDecorator
#include "i_cpf_task.hpp"            // ICPFTask
#include "i_driver_communicator.hpp" // IDriverCommunicator
#include "i_storage.hpp"             // IStorage
#include "logger.hpp"                // Logger
#include "singleton.hpp"             // Singleton

namespace cloudonus
{

ReadTask::ReadTask(Args args_)
    : ICPFTask(IPriority::MID), m_args(std::move(args_))
{
}

void ReadTask::Execute()
{
    // aliasing ctor: points at the DriverData, shares the decorator's ownership
    std::shared_ptr<DriverData> data(m_args, &m_args->GetData());
    Logger* logger = Singleton<Logger>::GetInstance();

    // order matters: fill the chunk from storage, THEN reply with it
    try
    {
        if (DriverData::Status::FAILURE == m_args->GetStorage().Read(data))
        {
            data->SetError(DriverData::Status::FAILURE);
            logger->Log("READ: storage failed offset=" + std::to_string(data->GetOffset()),
                        Logger::Level::ERROR, true, __FILE__, __LINE__);
        }
    }
    catch (const std::bad_alloc& e)
    {
        data->SetError(DriverData::Status::FAILURE);
        logger->Log(std::string("READ: out of memory: ") + e.what(),
                    Logger::Level::ERROR, true, __FILE__, __LINE__);
    }
    catch (const std::system_error& e)
    {
        data->SetError(DriverData::Status::FAILURE);
        logger->Log(std::string("READ: system error: ") + e.what(),
                    Logger::Level::ERROR, true, __FILE__, __LINE__);
    }
    catch (const std::exception& e)
    {
        data->SetError(DriverData::Status::FAILURE);
        logger->Log(std::string("READ: unexpected exception: ") + e.what(),
                    Logger::Level::ERROR, true, __FILE__, __LINE__);
    }

    // always reply, or the kernel waits forever on this request
    if (DriverData::Status::FAILURE == m_args->GetDriver().SendReply(data))
    {
        logger->Log("READ: reply failed offset=" + std::to_string(data->GetOffset()),
                    Logger::Level::ERROR, true, __FILE__, __LINE__);
    }
}

} // namespace cloudonus
