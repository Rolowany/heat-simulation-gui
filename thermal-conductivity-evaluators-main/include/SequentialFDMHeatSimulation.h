#ifndef SEQUENTIALFDMHEATSIMULATION_H
#define SEQUENTIALFDMHEATSIMULATION_H

#include <string>
#include "SequentialSimulation.h"

namespace conductivity_evaluators
{

    const std::string dir = "../heat";

    // Sequential (single-threaded CPU) heat simulation using the finite difference method.
    class SequentialFDMHeatSimulation : public SequentialSimulation
    {
        void static save_heat_data(int height, int width, simulation_value_t **board, simulation_value_t maxTemp, simulation_steps_index_t timestep);

    public:
        SequentialFDMHeatSimulation(int boardHeight, int boardWidth, const SimulationParams &params = SimulationParams{})
            : SequentialSimulation(boardHeight, boardWidth, params) {};

        simulation_value_t evaluateSystemLayout(
            const simulation_value_t *k,
            const simulation_value_t *invC,
            const simulation_value_t *qGen,
            simulation_value_t **returnedFinalTemperatures = NULL,
            simulation_steps_index_t *returnedEquilibriumMoment = NULL,
            const FrameCallback onFrame = nullptr) override;
    };

}

using conductivity_evaluators::SequentialFDMHeatSimulation;

#endif // SEQUENTIALFDMHEATSIMULATION_H
