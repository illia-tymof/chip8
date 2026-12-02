#include "timer.h"

void Timer::reset()
{
    m_start = Clock::now();
}

double Timer::elapsed()
{
    return std::chrono::duration_cast<Second>(Clock::now() - m_start).count();
}