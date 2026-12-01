#include "move_selector.hpp"

#include <algorithm>
#include <limits>
#include "globals.hpp"

Move_Selector::Iterator::Iterator(
    const MOVE_SELECTOR_FSM_STATE                            state,
    const Chess_Board&                                       cb,
    const Chess_Move&                                        hash_move,
    Move_Generation_List&                                    tactical_moves,
    Move_Generation_List&                                    quiet_moves,
    Optional_Reference<const Search_Quiet_Cont_Hist_Stack>   q_cont_hist_stack,
    Optional_Reference<const Search_Capture_Cont_Hist_Stack> c_cont_hist_stack,
    const MVV_LVA_Array&                                     mvv_lva_array,
    const bool                                               tactical_only) :
    m_state(state),
    m_tactical_only(tactical_only),
    m_hash_move(hash_move),
    m_current_move(m_hash_move),
    m_tactical_move_list(tactical_moves),
    m_quiet_move_list(quiet_moves),
    m_tactical_move_index(-1),
    m_quiet_move_index(-1),
    m_q_cont_hist_stack(q_cont_hist_stack),
    m_c_cont_hist_stack(c_cont_hist_stack),
    m_see(cb),
    m_mvv_lva_array(mvv_lva_array)
{
    // SEE score heavily depends on the position so don't use a TT move's SEE
    // score.
    m_hash_move.see_score = UNKNOWN_SEE_SCORE;

    if (m_state != DONE) { advance_fsm(); }
}

const Chess_Move& Move_Selector::Iterator::operator*() const
{
    return m_current_move;
}

Move_Selector::Iterator& Move_Selector::Iterator::operator++()
{
    advance_fsm();
    return *this;
}

bool Move_Selector::Iterator::operator==(
    const Move_Selector::Iterator& other) const
{
    return (other.m_state == m_state);
}

bool Move_Selector::Iterator::operator!=(
    const Move_Selector::Iterator& other) const
{
    return (other.m_state != m_state);
}

void Move_Selector::Iterator::generate_tactical_moves()
{
    // Remove the hash move from the list, we have already emitted the hash move
    // at this point.
    const auto end = std::remove_if(m_tactical_move_list.begin(),
                                    m_tactical_move_list.end(),
                                    [this](const Chess_Move& move)
                                    { return move.is_same_move(m_hash_move); });
    m_tactical_move_list.truncate(end - m_tactical_move_list.begin() - 1);

    for (Chess_Move& move : m_tactical_move_list)
    {
        if (move.is_capture || move.is_en_passant)
        {
            const PIECES victim =
                move.is_en_passant ? PIECES::PAWN : move.captured_piece;

            move.score = m_mvv_lva_array[move.moving_piece][victim];

            if (move.is_capture && m_c_cont_hist_stack.has_ref())
            {
                move.score += m_c_cont_hist_stack.get_ref().get_score(move);
            }
        }

        if (move.is_promotion)
        {
            move.score +=
                MOVE_SELECTOR_MVV_LVA_ATTACKER_VALUES[move.promoted_piece];
        }
    }

    const auto begin = m_tactical_move_list.begin();

    const auto capturing_promotion_end =
        std::partition(begin,
                       end,
                       [](const Chess_Move& move)
                       { return move.is_promotion && move.is_capture; });

    const auto quiet_promotion_end = std::partition(
        capturing_promotion_end,
        end,
        [](const Chess_Move& move) { return move.is_promotion; });

    const auto good_capture_end =
        std::partition(quiet_promotion_end,
                       end,
                       [this](Chess_Move& move)
                       {
                           if (move.score <= 0) { return false; }
                           move.see_score = m_see.evaluate(move, 1);
                           return (move.see_score >= 0);
                       });

    std::sort(begin, capturing_promotion_end, std::greater<Chess_Move>());

    m_capturing_promotion_end = capturing_promotion_end - begin;
    m_quiet_promotion_end     = quiet_promotion_end - begin;
    m_good_capture_end        = good_capture_end - begin;
}

void Move_Selector::Iterator::generate_quiet_moves()
{
    // Remove the hash move from the list, we have already emitted the hash move
    // at this point.
    const auto end = std::remove_if(m_quiet_move_list.begin(),
                                    m_quiet_move_list.end(),
                                    [this](const Chess_Move& move)
                                    { return move.is_same_move(m_hash_move); });
    m_quiet_move_list.truncate(end - m_quiet_move_list.begin() - 1);

    for (Chess_Move& move : m_quiet_move_list)
    {
        move.score = m_q_cont_hist_stack.has_ref()
                       ? m_q_cont_hist_stack.get_ref().get_score(move)
                       : 0;
    }

    const auto begin          = m_quiet_move_list.begin();
    const auto good_quiet_end = std::partition(begin,
                                               end,
                                               [this](Chess_Move& move)
                                               {
                                                   if (move.score <= 0)
                                                   {
                                                       return false;
                                                   }
                                                   move.see_score =
                                                       m_see.evaluate(move, 1);
                                                   return (move.see_score >= 0);
                                               });

    std::sort(begin, good_quiet_end, std::greater<Chess_Move>());

    m_good_quiet_end = good_quiet_end - begin;
}

void Move_Selector::Iterator::advance_fsm()
{
    switch (m_state)
    {
        case EMIT_HASH_MOVE:
            m_state = GENERATE_TACTICAL_MOVES;

            if (m_hash_move.has_move())
            {
                m_current_move = m_hash_move;
                return;
            }

            FALLTHROUGH;
        case GENERATE_TACTICAL_MOVES:
            generate_tactical_moves();
            m_state = EMIT_CAPTURING_PROMOTION;
            FALLTHROUGH;
        case EMIT_CAPTURING_PROMOTION:
            if ((m_tactical_move_index + 1) < m_capturing_promotion_end)
            {
                m_current_move = m_tactical_move_list[++m_tactical_move_index];
                return;
            }

            std::sort(m_tactical_move_list.begin() + m_capturing_promotion_end,
                      m_tactical_move_list.begin() + m_quiet_promotion_end,
                      std::greater<Chess_Move>());

            m_state = EMIT_QUIET_PROMOTION;
            FALLTHROUGH;
        case EMIT_QUIET_PROMOTION:
            if ((m_tactical_move_index + 1) < m_quiet_promotion_end)
            {
                m_current_move = m_tactical_move_list[++m_tactical_move_index];
                return;
            }

            std::sort(m_tactical_move_list.begin() + m_quiet_promotion_end,
                      m_tactical_move_list.begin() + m_good_capture_end,
                      std::greater<Chess_Move>());

            m_state = EMIT_GOOD_CAPTURE;
            FALLTHROUGH;
        case EMIT_GOOD_CAPTURE:
            if ((m_tactical_move_index + 1) < m_good_capture_end)
            {
                m_current_move = m_tactical_move_list[++m_tactical_move_index];
                return;
            }

            m_state = GENERATE_QUIET_MOVES;
            FALLTHROUGH;
        case GENERATE_QUIET_MOVES:
            if (!m_tactical_only) { generate_quiet_moves(); }
            m_state = EMIT_GOOD_QUIET;
            FALLTHROUGH;
        case EMIT_GOOD_QUIET:
            if ((m_quiet_move_index + 1) < m_good_quiet_end)
            {
                m_current_move = m_quiet_move_list[++m_quiet_move_index];
                return;
            }

            std::sort(m_tactical_move_list.begin() + m_good_capture_end,
                      m_tactical_move_list.end(),
                      std::greater<Chess_Move>());

            m_state = EMIT_BAD_CAPTURE;
            FALLTHROUGH;
        case EMIT_BAD_CAPTURE:
            if (m_tactical_move_index < m_tactical_move_list.get_max_index())
            {
                m_current_move = m_tactical_move_list[++m_tactical_move_index];
                return;
            }

            if (!m_tactical_only)
            {
                std::sort(m_quiet_move_list.begin() + m_good_quiet_end,
                          m_quiet_move_list.end(),
                          std::greater<Chess_Move>());
            }

            m_state = EMIT_BAD_QUIET;
            FALLTHROUGH;
        case EMIT_BAD_QUIET:
            if (m_quiet_move_index < m_quiet_move_list.get_max_index())
            {
                m_current_move = m_quiet_move_list[++m_quiet_move_index];
                return;
            }

            m_state = DONE;
            FALLTHROUGH;
        case DONE: return;
    }
}

Move_Selector::Iterator Move_Selector::begin()
{
    return Move_Selector::Iterator(MOVE_SELECTOR_FSM_STATE::EMIT_HASH_MOVE,
                                   m_chess_board,
                                   m_hash_move,
                                   m_tactical_move_list,
                                   m_quiet_move_list,
                                   m_q_cont_hist_stack,
                                   m_c_cont_hist_stack,
                                   m_mvv_lva_array,
                                   m_tactical_only);
}

Move_Selector::Move_Selector(const Chess_Board& cb,
                             const Chess_Move&  hash_move,
                             const bool         tactical_only) :
    m_chess_board(cb),
    m_hash_move((tactical_only && hash_move.is_quiet_move()) ? Chess_Move {}
                                                             : hash_move),
    m_tactical_only(tactical_only)
{
    generate_moves_matrix();
}

Move_Selector::Move_Selector(
    const Chess_Board&                    cb,
    const Chess_Move&                     hash_move,
    const Search_Quiet_Cont_Hist_Stack&   q_cont_hist_stack,
    const Search_Capture_Cont_Hist_Stack& c_cont_hist_stack) :
    m_chess_board(cb),
    m_hash_move(hash_move),
    m_q_cont_hist_stack(q_cont_hist_stack),
    m_c_cont_hist_stack(c_cont_hist_stack)
{
    generate_moves_matrix();
}

void Move_Selector::generate_moves_matrix()
{
    Move_Generator generator(m_chess_board);

    bool is_hash_move_legal;

    if (m_tactical_only)
    {
        is_hash_move_legal =
            generator.generate_all_moves<MOVE_GENERATION_TYPE::TACTICAL>(
                m_moves_matrix,
                m_tactical_move_list,
                m_quiet_move_list,
                m_hash_move);
    }
    else
    {
        is_hash_move_legal =
            generator.generate_all_moves<MOVE_GENERATION_TYPE::ALL>(
                m_moves_matrix,
                m_tactical_move_list,
                m_quiet_move_list,
                m_hash_move);
    }
    if (!is_hash_move_legal) { m_hash_move = Chess_Move {}; }
}

MVV_LVA_Array Move_Selector::generate_mvv_lva_array()
{
    MVV_LVA_Array return_value;

    for (uint8_t attacker = PIECES::PAWN; attacker <= PIECES::KING; ++attacker)
    {
        for (uint8_t victim = PIECES::PAWN; victim <= PIECES::QUEEN; ++victim)
        {
            return_value[attacker][victim] =
                ((MOVE_SELECTOR_MVV_LVA_ATTACKER_VALUES[victim]
                  + (NUM_OF_UNIQUE_PIECES_PER_PLAYER * 100))
                 - (MOVE_SELECTOR_MVV_LVA_ATTACKER_VALUES[attacker] / 10));
        }
    }

    return return_value;
}
