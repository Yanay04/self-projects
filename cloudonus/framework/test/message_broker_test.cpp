/***********************************************
 * Written by: Yanay Shem Tov
 ***********************************************/

#include <cstddef>
#include <cstdio> // std::printf
#include <iostream>
#include <new>

#include "logger.hpp"
#include "message_broker.hpp"

namespace cloudonus
{
struct TempChange
{
    int m_new_temp;
};

class Temp
{
public:
    explicit Temp(Dispatcher<TempChange>* dispatcher_)
        : m_dispatcher(dispatcher_)
    {
    }

    void ChangeTemp(int new_temp_)
    {
        FunctionLog log("changetmp");
        m_temp = new_temp_;
        m_dispatcher->NotifyAll(TempChange{m_temp});
    }

private:
    Dispatcher<TempChange>* m_dispatcher;
    int m_temp = 22;
};

class Conditioner
{
public:
    void OnTempChange(const TempChange& event_)
    {
        m_last_temp = event_.m_new_temp;
        std::cout << "temp is " << m_last_temp << std::endl;

        if (m_last_temp >= 25)
        {
            std::cout << "turning on ac" << std::endl;
        }
        if (m_last_temp < 25)
        {
            std::cout << "turning off ac" << std::endl;
        }
    }

    void Stop()
    {
        m_isStopped = true;
    }

    int GetLastTemp() const
    {
        return m_last_temp;
    }

    bool IsStop() const
    {
        return m_isStopped;
    }

private:
    int m_last_temp = 0;
    bool m_isStopped = false;
};

} // namespace cloudonus

using namespace cloudonus;
int main()
{
    std::srand(time(nullptr));
    Dispatcher<TempChange>* dispatch = new Dispatcher<TempChange>;

    Temp temp(dispatch);
    Conditioner ac;

    CallBack<TempChange, Conditioner> ac_call(dispatch,
                                              ac,
                                              &Conditioner::OnTempChange,
                                              &Conditioner::Stop);
    size_t counter = 0;
    while (!ac.IsStop())
    {
        int random_num = (std::rand() % 11) + 20;
        temp.ChangeTemp(random_num);
        counter++;
        if (ac.GetLastTemp() == 30)
        {
            std::cout << "ac melted" << std::endl;
            delete dispatch;
        }
    }

    return 0;
}
