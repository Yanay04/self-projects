//**********************************************
// Written by: Yanay Shem Tov
//
//**********************************************

#include "stop_task.hpp" // StopTask API
#include "cpf.hpp"       // CPF

namespace cloudonus
{

StopTask::StopTask(CPF<Key, Args>& cpf_)
    : ICPFTask(IPriority::HIGH), m_cpf(cpf_)
{
}

void StopTask::Execute()
{
    m_cpf.Stop();
}

} // namespace cloudonus
