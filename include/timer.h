#ifndef TIMER_H
#define TIMER_H

#include <chrono>

class Timer
{
public:
    Timer()
    {
    }

    void reset();
    double elapsed();

private:
    using Clock = std::chrono::steady_clock;
    using Second = std::chrono::duration<double, std::ratio<1>>;
    std::chrono::time_point<Clock> m_start { Clock::now() };
};

#endif