//  ***********************************************
//  * Written by: Yanay Shem Tov
//  *
//  * Description: Interface for ICPFTask
//  *
//  ***********************************************

#ifndef CLOUDONUS_I_CPF_TASK_HPP
#define CLOUDONUS_I_CPF_TASK_HPP

#include "i_task.hpp" // ITask Interface

namespace cloudonus
{

class ICPFTask : public ITask
{
public:
    enum class IPriority
    {
        LOW = int(ITask::Priority::LOW),
        MID = int(ITask::Priority::MID),
        HIGH = int(ITask::Priority::HIGH)
    };

    explicit ICPFTask(IPriority priority_ = IPriority::MID);
};

} // namespace cloudonus

#endif // CLOUDONUS_I_CPF_TASK_HPP