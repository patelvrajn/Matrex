#pragma once

#include <algorithm>
#include <compare>
#include <cstdint>
#include <cstdlib>
#include <iosfwd>

#include "fixed_point.hpp"

// Sign is Positive && Mating Bit Set = Friendly player has opponent in mating
// net (value = encoded plys to mate, if 0 plys = checkmate)
// Sign is Negative && Mating Bit Set = Friendly player is in an opponent's
// mating net (value = encoded plys to mate, if 0 plys = checkmate)
// Sign is Positive && Mating Bit Unset = Friendly player has advantage
// (value > 0) or is drawing (value = 0).
// Sign is Negative && Mating Bit Unset = Friendly player has disadvantage
// (value > 0) or is drawing (value = 0).

constexpr Fixed_Point_Int_Storage_Type MAXIMUM_PLYS_TO_MATE = 128;

enum ESCORE : Fixed_Point_Int_Storage_Type
{
    NEGATIVE_INFINITY = -8191, // -(2^13 - 1); Evaluation should never be this.
    LOSING_MATE_MIN   = NEGATIVE_INFINITY + 1,
    LOSING_MATE_MAX   = LOSING_MATE_MIN + MAXIMUM_PLYS_TO_MATE,
    EVALUATION_MIN    = LOSING_MATE_MAX + 1, // Non-mating minimum evaluation
    DRAW              = 0,
    POSITIVE_INFINITY = -NEGATIVE_INFINITY, // Evaluation should never be this.
    WINNING_MATE_MAX  = POSITIVE_INFINITY - 1,
    WINNING_MATE_MIN  = WINNING_MATE_MAX - MAXIMUM_PLYS_TO_MATE,
    EVALUATION_MAX    = WINNING_MATE_MIN - 1, // Non-mating maximum evaluation
};

constexpr Matrex_FP_Int FP_NEGATIVE_INFINITY =
    Matrex_FP_Int::from_integer(ESCORE::NEGATIVE_INFINITY);
constexpr Matrex_FP_Int FP_POSITIVE_INFINITY =
    Matrex_FP_Int::from_integer(ESCORE::POSITIVE_INFINITY);

constexpr Matrex_FP_Int FP_EVALUATION_MIN =
    Matrex_FP_Int::from_integer(ESCORE::EVALUATION_MIN);
constexpr Matrex_FP_Int FP_EVALUATION_MAX =
    Matrex_FP_Int::from_integer(ESCORE::EVALUATION_MAX);

constexpr Matrex_FP_Int FP_WINNING_MATE_MAX =
    Matrex_FP_Int::from_integer(ESCORE::WINNING_MATE_MAX);
constexpr Matrex_FP_Int FP_WINNING_MATE_MIN =
    Matrex_FP_Int::from_integer(ESCORE::WINNING_MATE_MIN);

constexpr Matrex_FP_Int FP_LOSING_MATE_MAX =
    Matrex_FP_Int::from_integer(ESCORE::LOSING_MATE_MAX);
constexpr Matrex_FP_Int FP_LOSING_MATE_MIN =
    Matrex_FP_Int::from_integer(ESCORE::LOSING_MATE_MIN);

struct Score_Fields
{
    // Only using 13 bit values needed to represent the integer portion of the
    // score, 14th bit is in case of overflow during addition of scores. Note:
    // the total number of bits here must be less than 32.
    uint32_t value : 14 + MATREX_FP_INT_FRACTIONAL_BITS;
    uint32_t mate  : 1;
    uint32_t sign
        : 1; // Needed in order to distinguish between friendly and
             // enemy checkmates because plys to mate would equal zero.
};

class Score
{
  public:

    constexpr Score();
    explicit constexpr Score(const Fixed_Point_Int_Storage_Type evaluation);
    explicit constexpr Score(const Matrex_FP_Int evaluation);
    constexpr Score(Score_Fields fields);

    constexpr Fixed_Point_Int_Storage_Type to_int() const;
    constexpr Matrex_FP_Int                to_fixed_point() const;
    static constexpr Score from_int(Fixed_Point_Int_Storage_Type i);

    constexpr bool      is_mating_score() const;
    constexpr Depth_Int mate_in() const;
    constexpr bool      is_friendly_mate() const;
    constexpr bool      is_enemy_mate() const;
    constexpr bool      is_checkmate() const;

    constexpr bool is_draw() const;

    constexpr bool operator==(const Score& other) const;
    constexpr bool operator==(const Matrex_FP_Int other) const;
    constexpr bool operator==(const Fixed_Point_Int_Storage_Type other) const;
    constexpr bool operator==(const double other) const;

    constexpr auto operator<=>(const Score& other) const;
    constexpr auto operator<=>(const Matrex_FP_Int other) const;
    constexpr auto operator<=>(const Fixed_Point_Int_Storage_Type other) const;
    constexpr auto operator<=>(const double other) const;

    constexpr Score operator+(const Score& other) const;
    constexpr Score operator-(const Score& other) const;
    constexpr Score operator/(const Score& other) const;
    constexpr Score operator*(const Score& other) const;
    constexpr Score operator-() const;

    constexpr Score& operator+=(const Score& other);
    constexpr Score& operator-=(const Score& other);
    constexpr Score& operator/=(const Score& other);
    constexpr Score& operator*=(const Score& other);

    constexpr Score operator+(const Matrex_FP_Int other) const;
    constexpr Score operator-(const Matrex_FP_Int other) const;
    constexpr Score operator/(const Matrex_FP_Int other) const;
    constexpr Score operator*(const Matrex_FP_Int other) const;

    constexpr Score& operator+=(const Matrex_FP_Int other);
    constexpr Score& operator-=(const Matrex_FP_Int other);
    constexpr Score& operator/=(const Matrex_FP_Int other);
    constexpr Score& operator*=(const Matrex_FP_Int other);

    constexpr Score operator+(const Fixed_Point_Int_Storage_Type other) const;
    constexpr Score operator-(const Fixed_Point_Int_Storage_Type other) const;
    constexpr Score operator/(const Fixed_Point_Int_Storage_Type other) const;
    constexpr Score operator*(const Fixed_Point_Int_Storage_Type other) const;

    constexpr Score& operator+=(const Fixed_Point_Int_Storage_Type other);
    constexpr Score& operator-=(const Fixed_Point_Int_Storage_Type other);
    constexpr Score& operator/=(const Fixed_Point_Int_Storage_Type other);
    constexpr Score& operator*=(const Fixed_Point_Int_Storage_Type other);

    constexpr Score operator+(const double other) const;
    constexpr Score operator-(const double other) const;
    constexpr Score operator/(const double other) const;
    constexpr Score operator*(const double other) const;

    constexpr Score& operator+=(const double other);
    constexpr Score& operator-=(const double other);
    constexpr Score& operator/=(const double other);
    constexpr Score& operator*=(const double other);

    friend std::ostream& operator<<(std::ostream& os, const Score s);

    Score_Fields m_fields;
};

constexpr auto Score::operator<=>(const Score& other) const
{
    return (to_int() <=> other.to_int());
}

constexpr auto Score::operator<=>(const Matrex_FP_Int other) const
{
    return (to_fixed_point() <=> other);
}

constexpr auto
Score::operator<=>(const Fixed_Point_Int_Storage_Type other) const
{
    return (to_fixed_point() <=> Matrex_FP_Int::from_integer(other));
}

constexpr auto Score::operator<=>(const double other) const
{
    return (to_fixed_point() <=> Matrex_FP_Int::from_double(other));
}

constexpr bool Score::operator==(const Score& other) const
{
    return (to_int() == other.to_int());
}

constexpr bool Score::operator==(const Matrex_FP_Int other) const
{
    return (to_fixed_point() == other);
}

constexpr bool Score::operator==(const Fixed_Point_Int_Storage_Type other) const
{
    return (to_fixed_point() == Matrex_FP_Int::from_integer(other));
}

constexpr bool Score::operator==(const double other) const
{
    return (to_fixed_point() == Matrex_FP_Int::from_double(other));
}

constexpr Score::Score() : m_fields {.value = 0, .mate = 0, .sign = 0} {}

constexpr Score::Score(const Fixed_Point_Int_Storage_Type evaluation)
{
    Score s  = Score::from_int(evaluation);
    m_fields = s.m_fields;
}

constexpr Score::Score(const Matrex_FP_Int evaluation) :
    Score(evaluation.get_value())
{
}

constexpr Score::Score(Score_Fields fields) : m_fields(fields) {}

constexpr Fixed_Point_Int_Storage_Type Score::to_int() const
{
    if (m_fields.mate) // Mating evaluation.
    {
        const Fixed_Point_Int_Storage_Type fixed_point_mate =
            m_fields.value << MATREX_FP_INT_FRACTIONAL_BITS;

        if (m_fields.sign) // Negative
        {
            return FP_LOSING_MATE_MIN.get_value() + fixed_point_mate;
        }
        else // Positive
        {
            return FP_WINNING_MATE_MAX.get_value() - fixed_point_mate;
        }
    }
    else // Normal evaluation.
    {
        if (m_fields.sign) // Negative
        {
            return -static_cast<Fixed_Point_Int_Storage_Type>(m_fields.value);
        }
        else // Positive
        {
            return m_fields.value;
        }
    }
}

constexpr Matrex_FP_Int Score::to_fixed_point() const
{
    return Matrex_FP_Int::from_value(to_int());
}

constexpr Score Score::from_int(Fixed_Point_Int_Storage_Type i)
{
    Score return_score;
    return_score.m_fields.sign = (i < 0);

    const uint32_t abs_i = std::abs(i);

    if (i == FP_NEGATIVE_INFINITY.get_value())
    {
        return_score.m_fields.value = abs_i;
        return_score.m_fields.mate  = 0;
        return return_score;
    }

    if (i == FP_POSITIVE_INFINITY.get_value())
    {
        return_score.m_fields.value = abs_i;
        return_score.m_fields.mate  = 0;
        return return_score;
    }

    if (abs_i >= FP_WINNING_MATE_MIN.get_value())
    { // Mating evaluation.

        return_score.m_fields.mate = 1;

        if (return_score.m_fields.sign) // i is negative
        {
            // This gives the plys to mate because:
            //    i - FP_LOSING_MATE_MIN
            //    = (FP_LOSING_MATE_MIN + N) - FP_LOSING_MATE_MIN
            //    = N
            const uint32_t plys_to_mate = i - FP_LOSING_MATE_MIN.get_value();
            return_score.m_fields.value =
                plys_to_mate >> MATREX_FP_INT_FRACTIONAL_BITS;
        }
        else // i is positive
        {
            const uint32_t plys_to_mate =
                FP_WINNING_MATE_MAX.get_value()
                - i; // A higher i means closer to checkmate.
            return_score.m_fields.value =
                plys_to_mate >> MATREX_FP_INT_FRACTIONAL_BITS;
        }
    }
    else // Normal evaluation.
    {
        return_score.m_fields.mate  = 0;
        return_score.m_fields.value = abs_i;
    }

    return return_score;
}

constexpr bool Score::is_mating_score() const { return m_fields.mate; }

constexpr Depth_Int Score::mate_in() const
{
    return m_fields.value; // Assumes a check for is_mating_score is done.
}

constexpr bool Score::is_friendly_mate() const
{
    return ((m_fields.mate == 1) && (m_fields.sign == 0));
}

constexpr bool Score::is_enemy_mate() const
{
    return ((m_fields.mate == 1) && (m_fields.sign == 1));
}

constexpr bool Score::is_checkmate() const
{
    return ((m_fields.mate == 1) && (m_fields.value == 0));
}

constexpr bool Score::is_draw() const
{
    return ((m_fields.mate == 0) && (m_fields.value == 0));
}

constexpr Score Score::operator+(const Score& other) const
{
    return (*this) + other.to_fixed_point();
}

constexpr Score Score::operator-(const Score& other) const
{
    return (*this) - other.to_fixed_point();
}

constexpr Score Score::operator/(const Score& other) const
{
    return (*this) / other.to_fixed_point();
}

constexpr Score Score::operator*(const Score& other) const
{
    return (*this) * other.to_fixed_point();
}

constexpr Score Score::operator-() const { return Score(-to_fixed_point()); }

constexpr Score& Score::operator+=(const Score& other)
{
    return *this = (*this) + other;
}

constexpr Score& Score::operator-=(const Score& other)
{
    return *this = (*this) - other;
}

constexpr Score& Score::operator/=(const Score& other)
{
    return *this = (*this) / other;
}

constexpr Score& Score::operator*=(const Score& other)
{
    return *this = (*this) * other;
}

constexpr Score Score::operator+(const Matrex_FP_Int other) const
{
    return Score(std::clamp(to_fixed_point() + other,
                            FP_NEGATIVE_INFINITY,
                            FP_POSITIVE_INFINITY));
}

constexpr Score Score::operator-(const Matrex_FP_Int other) const
{
    return Score(std::clamp(to_fixed_point() - other,
                            FP_NEGATIVE_INFINITY,
                            FP_POSITIVE_INFINITY));
}

constexpr Score Score::operator/(const Matrex_FP_Int other) const
{
    return Score(std::clamp(to_fixed_point() / other,
                            FP_NEGATIVE_INFINITY,
                            FP_POSITIVE_INFINITY));
}

constexpr Score Score::operator*(const Matrex_FP_Int other) const
{
    return Score(std::clamp(to_fixed_point() * other,
                            FP_NEGATIVE_INFINITY,
                            FP_POSITIVE_INFINITY));
}

constexpr Score& Score::operator+=(const Matrex_FP_Int other)
{
    return *this = (*this) + other;
}

constexpr Score& Score::operator-=(const Matrex_FP_Int other)
{
    return *this = (*this) - other;
}

constexpr Score& Score::operator/=(const Matrex_FP_Int other)
{
    return *this = (*this) / other;
}

constexpr Score& Score::operator*=(const Matrex_FP_Int other)
{
    return *this = (*this) * other;
}

constexpr Score Score::operator+(const Fixed_Point_Int_Storage_Type other) const
{
    return (*this) + Matrex_FP_Int::from_integer(other);
}

constexpr Score Score::operator-(const Fixed_Point_Int_Storage_Type other) const
{
    return (*this) - Matrex_FP_Int::from_integer(other);
}

constexpr Score Score::operator/(const Fixed_Point_Int_Storage_Type other) const
{
    return (*this) / Matrex_FP_Int::from_integer(other);
}

constexpr Score Score::operator*(const Fixed_Point_Int_Storage_Type other) const
{
    return (*this) * Matrex_FP_Int::from_integer(other);
}

constexpr Score& Score::operator+=(const Fixed_Point_Int_Storage_Type other)
{
    return *this = (*this) + other;
}

constexpr Score& Score::operator-=(const Fixed_Point_Int_Storage_Type other)
{
    return *this = (*this) - other;
}

constexpr Score& Score::operator/=(const Fixed_Point_Int_Storage_Type other)
{
    return *this = (*this) / other;
}

constexpr Score& Score::operator*=(const Fixed_Point_Int_Storage_Type other)
{
    return *this = (*this) * other;
}

constexpr Score Score::operator+(const double other) const
{
    return (*this) + Matrex_FP_Int::from_double(other);
}

constexpr Score Score::operator-(const double other) const
{
    return (*this) - Matrex_FP_Int::from_double(other);
}

constexpr Score Score::operator/(const double other) const
{
    return (*this) / Matrex_FP_Int::from_double(other);
}

constexpr Score Score::operator*(const double other) const
{
    return (*this) * Matrex_FP_Int::from_double(other);
}

constexpr Score& Score::operator+=(const double other)
{
    return *this = (*this) + other;
}

constexpr Score& Score::operator-=(const double other)
{
    return *this = (*this) - other;
}

constexpr Score& Score::operator/=(const double other)
{
    return *this = (*this) / other;
}

constexpr Score& Score::operator*=(const double other)
{
    return *this = (*this) * other;
}
