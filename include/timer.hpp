#pragma once

#include <chrono>
#include <string>

constexpr uint64_t NANOSECONDS_IN_SECOND      = 1e9;
constexpr uint64_t NANOSECONDS_IN_MILLISECOND = 1e6;

class Timer
{
  public:

    Timer();

    void        start();
    uint64_t    elapsed() const;
    std::string elapsed_formatted() const;
    bool        is_search_time_expired(const uint64_t time_remaining_constraint,
                                       const uint64_t time_increment_constraint) const;

  private:

    std::chrono::time_point<std::chrono::high_resolution_clock> m_start;
};
