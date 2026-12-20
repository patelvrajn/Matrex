#include "timer.hpp"

#include <sstream>

Timer::Timer() : m_start(std::chrono::high_resolution_clock::now()) {}

void Timer::start() { m_start = std::chrono::high_resolution_clock::now(); }

uint64_t Timer::elapsed() const
{
    auto now = std::chrono::high_resolution_clock::now();

    return std::chrono::duration_cast<std::chrono::nanoseconds>(now - m_start)
        .count();
}

std::string Timer::elapsed_formatted() const
{
    const uint64_t nanoseconds = elapsed();
    const uint64_t seconds     = nanoseconds / NANOSECONDS_IN_SECOND;
    const uint64_t milliseconds =
        (nanoseconds / NANOSECONDS_IN_MILLISECOND) % 1000;

    std::ostringstream formatted;
    formatted << seconds / 60 << " minutes : " << seconds % 60
              << " seconds : " << milliseconds << " milliseconds ("
              << nanoseconds << " nanoseconds)";
    return formatted.str();
}

bool Timer::is_search_time_expired(
    const uint64_t time_remaining_constraint,
    const uint64_t time_increment_constraint) const
{
    // 1e6 converts milliseconds to nanoseconds, formula for time per move is
    // from CPW.
    return (
        elapsed()
        >= (((time_remaining_constraint * NANOSECONDS_IN_MILLISECOND) / 20)
            + ((time_increment_constraint * NANOSECONDS_IN_MILLISECOND) / 2)));
}
