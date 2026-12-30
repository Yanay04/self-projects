//**********************************************
// Written by: Yanay Shem Tov
//**********************************************

#ifndef CLOUDONUS_WRITE_TASK_HPP
#define CLOUDONUS_WRITE_TASK_HPP

#include <memory> // std::shared_ptr

#include "i_cpf_task.hpp" // ICPFTask

namespace cloudonus
{

class DriverDataDecorator;

class WriteTask : public ICPFTask
{
public:
    using Args = std::shared_ptr<DriverDataDecorator>;

    explicit WriteTask(Args args_);

    WriteTask(const WriteTask& other_) = delete;
    WriteTask& operator=(const WriteTask& other_) = delete;

private:
    void Execute() override;

    Args m_args;
};

} // namespace cloudonus

#endif // CLOUDONUS_WRITE_TASK_HPP
