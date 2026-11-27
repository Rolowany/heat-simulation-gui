#include "SequentialFEMHeatSimulation.h"

namespace conductivity_evaluators
{

    // TODO: implement
    simulation_value_t SequentialFEMHeatSimulation::evaluateSystemLayout(
        const simulation_value_t *k,
        const simulation_value_t *invC,
        const simulation_value_t *qGen,
        simulation_value_t **returnedFinalTemperatures,
        simulation_steps_index_t *returnedEquilibriumMoment,
        const FrameCallback onFrame)
    {
        std::vector<simulation_value_t> inputTs = std::vector<simulation_value_t>(boardHeight * boardWidth);
        simulation_value_t *outputTs = new simulation_value_t[boardHeight * boardWidth];

        for (int idx = 0; idx < boardHeight * boardWidth; ++idx)
        {
            inputTs[idx] = startTemperatures[idx];
            outputTs[idx] = startTemperatures[idx];
        }

        simulation_value_t maxT = inputTs[0];

        for (int i = 0; i < simulationSteps; i++)
        {
            for (int row = 1; row < boardHeight - 1; row++)
            {
                for (int col = 1; col < boardWidth - 1; col++)
                {
                    const int cellIndex = row * boardWidth + col;
                    const simulation_value_t currentT = inputTs[cellIndex];
                    simulation_value_t flow = 0;

                    simulation_value_t alpha_current = k[cellIndex] * invC[cellIndex];
                    simulation_value_t beta = qGen[cellIndex] * invC[cellIndex];

                    // order of neighbors: bottom, up, right, left
                    simulation_value_t alpha_neighbor;
                    alpha_neighbor = k[cellIndex + boardWidth] * invC[cellIndex + boardWidth];
                    flow += (inputTs[cellIndex + boardWidth] - currentT) *
                            ((k[cellIndex] == 0 || k[cellIndex + boardWidth] == 0) ? 0 : (alpha_current + alpha_neighbor) / 2);

                    alpha_neighbor = k[cellIndex - boardWidth] * invC[cellIndex - boardWidth];
                    flow += (inputTs[cellIndex - boardWidth] - currentT) *
                            ((k[cellIndex] == 0 || k[cellIndex - boardWidth] == 0) ? 0 : (alpha_current + alpha_neighbor) / 2);

                    alpha_neighbor = k[cellIndex + 1] * invC[cellIndex + 1];
                    flow += (inputTs[cellIndex + 1] - currentT) *
                            ((k[cellIndex] == 0 || k[cellIndex + 1] == 0) ? 0 : (alpha_current + alpha_neighbor) / 2);

                    alpha_neighbor = k[cellIndex - 1] * invC[cellIndex - 1];
                    flow += (inputTs[cellIndex - 1] - currentT) *
                            ((k[cellIndex] == 0 || k[cellIndex - 1] == 0) ? 0 : (alpha_current + alpha_neighbor) / 2);

                    simulation_value_t temperatureIncrease = delta_time * (flow + beta);
                    outputTs[cellIndex] += temperatureIncrease;

                    simulation_value_t errorDenominator = std::max(
                        std::fabs(inputTs[cellIndex]),
                        std::fabs(outputTs[cellIndex]));
                    if (returnedEquilibriumMoment != NULL && errorDenominator != 0 && std::fabs(temperatureIncrease / errorDenominator) >= ETA)
                    {
                        *returnedEquilibriumMoment = i;
                    }
                    maxT = std::max(maxT, outputTs[cellIndex]);
                }
            }

            // Reset DRAIN cells (invC == 0) to drainTemperature
            for (int idx = 0; idx < boardHeight * boardWidth; idx++)
            {
                if (invC[idx] == 0)
                {
                    outputTs[idx] = drainTemperature;
                }
            }

            std::memcpy(inputTs.data(), outputTs, boardHeight * boardWidth * sizeof(simulation_value_t));

            if (onFrame && !onFrame(i, inputTs))
            {
                break; // caller requested stop
            }
        }

        if (returnedFinalTemperatures != NULL)
        {
            *returnedFinalTemperatures = outputTs;
        }
        else
        {
            delete[] outputTs;
        }

        return -maxT;
    }

}
