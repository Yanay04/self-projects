//  ***********************************************
//  * Written by: Yanay Shem Tov
//  ***********************************************

#include "i_task.hpp" // ITask Interface
#include "logger.hpp" // FunctionLog class for logging

namespace cloudonus
{

ITask::ITask(Priority priority_)
    : m_priority(priority_)
{
    FunctionLog log("ITask:: Ctor");
}

bool ITask::operator<(const ITask& other_)
{
    FunctionLog log("ITask:: operator<");
    
    return m_priority < other_.m_priority;
}

} // namespace cloudonus
