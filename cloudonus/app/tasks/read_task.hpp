//**********************************************
// Written by: Yanay Shem Tov
//
// Description: READ task for the CPF
//  Fills the request's chunk from the storage, then replies to the driver.
//**********************************************

#ifndef CLOUDONUS_READ_TASK_HPP
#define CLOUDONUS_READ_TASK_HPP

#include <memory> // std::shared_ptr

#include "i_cpf_task.hpp" // ICPFTask

namespace cloudonus
{

class DriverDataDecorator;

class ReadTask : public ICPFTask
{
public:
    using Args = std::shared_ptr<DriverDataDecorator>;

    explicit ReadTask(Args args_);

    ReadTask(const ReadTask& other_) = delete;
    ReadTask& operator=(const ReadTask& other_) = delete;

private:
    void Execute() override;

    Args m_args;
};

} // namespace cloudonus

#endif // CLOUDONUS_READ_TASK_HPP
