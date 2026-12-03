#pragma once

#include <cstddef>
#include <iterator>
#include "chess_board.hpp"
#include "chess_move.hpp"
#include "globals.hpp"
#include "move_generator.hpp"
#include "static_exchange_evaluation.hpp"
#include "history.hpp"

constexpr Move_Score MOVE_SELECTOR_MVV_LVA_ATTACKER_VALUES[] =
    {1000, 3000, 3500, 5000, 9000, 30000};

// Attacker: Pawn, Knight, Bishop, Rook, Queen, King
// Victims: Pawn, Knight, Bishop, Rook, Queen
// mvv_lva_array[attacker][victim]
typedef Multi_Array<Move_Score, (PIECES::KING + 1), (PIECES::QUEEN + 1)>
    MVV_LVA_Array;

constexpr Depth_Int MAX_SEARCH_DEPTH_SOFT_LIMIT = 256;

using Search_Quiet_Cont_Hist_Stack =
    Quiet_Continuation_History_Stack<MAX_SEARCH_DEPTH_SOFT_LIMIT>;
using Search_Capture_Cont_Hist_Stack =
    Capture_Continuation_History_Stack<MAX_SEARCH_DEPTH_SOFT_LIMIT>;

enum MOVE_SELECTOR_FSM_STATE
{
    EMIT_HASH_MOVE,
    PARTITION_AND_SCORE_TACTICAL_MOVES,
    EMIT_CAPTURING_PROMOTION,
    EMIT_QUIET_PROMOTION,
    EMIT_GOOD_CAPTURE,
    PARTITION_AND_SCORE_QUIET_MOVES,
    EMIT_GOOD_QUIET,
    EMIT_BAD_CAPTURE,
    EMIT_BAD_QUIET,
    DONE
};

class Move_Selector
{
  public:

    class Iterator
    {
      public:

        Iterator(const MOVE_SELECTOR_FSM_STATE state,
                 const Chess_Board&            cb,
                 const Chess_Move&             hash_move,
                 Move_Generation_List&         tactical_moves,
                 Move_Generation_List&         quiet_moves,
                 Optional_Reference<const Search_Quiet_Cont_Hist_Stack>
                     q_cont_hist_stack,
                 Optional_Reference<const Search_Capture_Cont_Hist_Stack>
                                      c_cont_hist_stack,
                 const MVV_LVA_Array& mvv_lva_array,
                 bool                 tactical_only = false);
        const Chess_Move& operator*() const;
        Iterator&         operator++();
        bool              operator==(const Iterator& other) const;
        bool              operator!=(const Iterator& other) const;

        bool operator==(std::default_sentinel_t) const
        {
            return m_state == DONE;
        }

      private:

        MOVE_SELECTOR_FSM_STATE m_state;
        bool                    m_tactical_only;

        Chess_Move m_hash_move;

        Chess_Move m_current_move;

        Move_Generation_List& m_tactical_move_list;
        Move_Generation_List& m_quiet_move_list;

        int16_t m_tactical_move_index;
        int16_t m_quiet_move_index;

        // Ends of the partitioned tactical moves array.
        int16_t m_capturing_promotion_end = -1;
        int16_t m_quiet_promotion_end     = -1;
        int16_t m_good_capture_end        = -1;

        // Ends of the partitioned quiet moves array.
        int16_t m_good_quiet_end = -1;

        const Optional_Reference<const Search_Quiet_Cont_Hist_Stack>
            m_q_cont_hist_stack;
        const Optional_Reference<const Search_Capture_Cont_Hist_Stack>
            m_c_cont_hist_stack;

        Static_Exchange_Evaluator<Move_Score> m_see;

        const MVV_LVA_Array& m_mvv_lva_array;

        void advance_fsm();

        void partition_and_score_tactical_moves();
        void partition_and_score_quiet_moves();
    };

    Iterator begin();

    std::default_sentinel_t end() const { return {}; }

    bool empty() const
    {
        return ((m_tactical_move_list.get_max_index() < 0)
                && (m_quiet_move_list.get_max_index() < 0));
    }

    const Moves_Bitboard_Matrix& get_moves_matrix() const
    {
        return m_moves_matrix;
    }

    Move_Selector(const Chess_Board& cb,
                  const Chess_Move&  hash_move,
                  bool               tactical_only = false);
    Move_Selector(const Chess_Board&                    cb,
                  const Chess_Move&                     hash_move,
                  const Search_Quiet_Cont_Hist_Stack&   q_cont_hist_stack,
                  const Search_Capture_Cont_Hist_Stack& c_cont_hist_stack);

  private:

    const Chess_Board&    m_chess_board;
    Chess_Move            m_hash_move;
    bool                  m_tactical_only = false;
    Moves_Bitboard_Matrix m_moves_matrix;
    Move_Generation_List  m_tactical_move_list;
    Move_Generation_List  m_quiet_move_list;

    const Optional_Reference<const Search_Quiet_Cont_Hist_Stack>
        m_q_cont_hist_stack;
    const Optional_Reference<const Search_Capture_Cont_Hist_Stack>
        m_c_cont_hist_stack;

    static MVV_LVA_Array        generate_mvv_lva_array();
    inline static MVV_LVA_Array m_mvv_lva_array =
        Move_Selector::generate_mvv_lva_array();

    void generate_moves_matrix();
};
