//  ***********************************************
//  * Written by: Yanay Shem Tov
//  ***********************************************

#include "i_cpf_task.hpp" // ICPFTask Interface
#include "logger.hpp"   // FunctionLog class for logging

namespace cloudonus
{

ICPFTask::ICPFTask(IPriority priority_)
    : ITask(static_cast<ITask::Priority>(priority_))
{
    FunctionLog log("ICPFTask:: Ctor");
}

} // namespace cloudonus
