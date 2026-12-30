//**********************************************
// Written by: Yanay Shem Tov
//
// Description: CPF task that stops the CPF event loop. Registered for
//  DISCONNECT, the key the stdin and signal input sources return.
//
//**********************************************

#ifndef CLOUDONUS_STOP_TASK_HPP
#define CLOUDONUS_STOP_TASK_HPP

#include <memory> // std::shared_ptr

#include "driver_data.hpp" // DriverData::OperationType
#include "i_cpf_task.hpp"  // ICPFTask

namespace cloudonus
{

class DriverDataDecorator;

template <typename Key, typename Args>
class CPF;

class StopTask : public ICPFTask
{
public:
    using Key = DriverData::OperationType;
    using Args = std::shared_ptr<DriverDataDecorator>;

    // Non-owning: cpf_ must outlive the task.
    explicit StopTask(CPF<Key, Args>& cpf_);

    StopTask(const StopTask& other_) = delete;
    StopTask& operator=(const StopTask& other_) = delete;

private:
    // Runs on a ThreadPool worker; CPF::Stop is safe from any thread.
    void Execute() override;

    CPF<Key, Args>& m_cpf;
};

} // namespace cloudonus

#endif // CLOUDONUS_STOP_TASK_HPP
