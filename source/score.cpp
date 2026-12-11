#include "score.hpp"

#include <ostream>

std::ostream& operator<<(std::ostream& os, const Score s)
{
    os << s.to_int();

    return os;
}
