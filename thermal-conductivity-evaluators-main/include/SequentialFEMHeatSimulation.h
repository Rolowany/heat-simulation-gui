#ifndef SEQUENTIALFEMHEATSIMULATION_H
#define SEQUENTIALFEMHEATSIMULATION_H

#include "SequentialSimulation.h"

namespace conductivity_evaluators
{

    // Sequential (single-threaded CPU) heat simulation using the finite element method.
    // Not implemented yet - methods are empty stubs.
    class SequentialFEMHeatSimulation : public SequentialSimulation
    {
    public:
        SequentialFEMHeatSimulation(int boardHeight, int boardWidth, const SimulationParams &params = SimulationParams{})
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

using conductivity_evaluators::SequentialFEMHeatSimulation;

#endif // SEQUENTIALFEMHEATSIMULATION_H
