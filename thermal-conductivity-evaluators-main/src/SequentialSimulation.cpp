#include <algorithm>
#include <chrono>
#include <iostream>
#include <limits>
#include "SequentialSimulation.h"

#if defined(__has_include)
#if __has_include("env.h")
#include "env.h"
#endif
#endif

namespace conductivity_evaluators
{

    std::vector<simulation_value_t> SequentialSimulation::evaluateGeneration(
        const simulation_value_t *k_values,
        const simulation_value_t *invC_values,
        const simulation_value_t *qGen_values,
        int individualsNumber,
        simulation_value_t *minFinalTemperatures,
        simulation_steps_index_t *lastEquilibriumMoment)
    {
#ifdef BENCHMARK
        std::chrono::time_point<std::chrono::high_resolution_clock> start = std::chrono::high_resolution_clock::now();
#endif
        std::vector<simulation_value_t> results;
        if (minFinalTemperatures != NULL)
        {
            // initialize temperatures
            for (int i = 0; i < boardHeight * boardWidth; i++)
            {
                minFinalTemperatures[i] = std::numeric_limits<simulation_value_t>::infinity();
            }
        }

        if (lastEquilibriumMoment != NULL)
        {
            *lastEquilibriumMoment = 0;
        }

        int boardSize = boardHeight * boardWidth;
        for (int ind = 0; ind < individualsNumber; ind++)
        {
            const simulation_value_t *indK = k_values + ind * boardSize;
            const simulation_value_t *indInvC = invC_values + ind * boardSize;
            const simulation_value_t *indQGen = qGen_values + ind * boardSize;

            simulation_value_t *finalTemperatures = nullptr;
            simulation_steps_index_t equilibriumMoment = 0;
            results.push_back(evaluateSystemLayout(indK, indInvC, indQGen, &finalTemperatures, &equilibriumMoment));

            if (minFinalTemperatures != NULL && finalTemperatures != nullptr)
            {
                for (int i = 0; i < boardSize; i++)
                {
                    minFinalTemperatures[i] = std::min(minFinalTemperatures[i], finalTemperatures[i]);
                }
            }
            delete[] finalTemperatures;

            if (lastEquilibriumMoment != NULL)
            {
                *lastEquilibriumMoment = std::max(*lastEquilibriumMoment, equilibriumMoment);
            }
        }
#ifdef BENCHMARK
        std::chrono::time_point<std::chrono::high_resolution_clock> stop = std::chrono::high_resolution_clock::now();
        std::cout << "BENCHMARK: generation evaluation took "
                  << std::chrono::duration_cast<std::chrono::microseconds>(stop - start).count()
                  << " microseconds" << std::endl;
#endif
        return results;
    }

}
