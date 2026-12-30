//  ***********************************************
//  * Written by: Yanay Shem Tov
//  *
//  * Description: Interface for ITask
//  *
//  ***********************************************

#ifndef CLOUDONUS_I_TASK_HPP
#define CLOUDONUS_I_TASK_HPP

namespace cloudonus
{

// You should inherit from ICPFTask
// Every concrete task must implement a static CreateFunc and an Execute() function
// Execute is part of private for encapsulation: Only ThreadPool should be able to execute a task.
class ITask
{
public:
    enum class Priority
    {
        LOW = 0,
        MID = 1,
        HIGH = 2,
        ADMIN // Reserved for internal thread pool tasks.
    };

    virtual ~ITask() = default;

    ITask(const ITask& other_) = delete;
    ITask& operator=(const ITask& other_) = delete;

protected:
    explicit ITask(Priority priority_);

private:
    virtual void Execute() = 0;
    bool operator<(const ITask& other_);

    Priority m_priority;

    friend class ThreadPool;
};

} // namespace cloudonus

#endif // CLOUDONUS_I_TASK_HPP
