#include <iostream>

#include "tuner.hpp"
#include "uci.hpp"
#include "bench.hpp"

/*******************************************************************************
    Only the entry point (main) function should be in this file because this
    file is excluded from testing.
*******************************************************************************/

int main(int argc, char* argv[])
{
    if (argc == 1)
    {
        UCI uci;
        uci.loop();
    }
    else
    {
        if (std::string(argv[1]) == "tune")
        {
            // std::ofstream log_file("../../../source/assets/tuner.log");
            std::ifstream dataset_file(
                "../../../source/assets/lichess-big3-resolved.book");
            std::ofstream output_file(
                "../../../source/assets/evaluation_terms.hpp");
            Tuner tuner(std::cout, dataset_file, output_file);
            tuner.tune();
        }
        else if (std::string(argv[1]) == "bench")
        {
            constexpr Depth_Int PERFT_BENCH_DEPTH  = 5;
            constexpr Depth_Int SEARCH_BENCH_DEPTH = 10;

            Performance_Bench pb;
            pb.bench_move_generation(PERFT_BENCH_DEPTH);
            pb.bench_search(SEARCH_BENCH_DEPTH);
        }
        else
        {
            std::cerr << "Invalid argument." << std::endl;
        }
    }

    return 0;
}
