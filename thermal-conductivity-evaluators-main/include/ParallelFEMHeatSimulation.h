#ifndef PARALLELFEMHEATSIMULATION_H
#define PARALLELFEMHEATSIMULATION_H

#include <vector>
#include "ParallelSimulation.h"

namespace conductivity_evaluators
{

    // Parallel (OpenCL) heat simulation using the finite element method.
    // Not implemented yet - methods are empty stubs.
    class ParallelFEMHeatSimulation : public ParallelSimulation
    {
    public:
        ParallelFEMHeatSimulation(int boardHeight, int boardWidth, const SimulationParams &params = SimulationParams{});

    protected:
        void buildProgram() override;

        std::vector<simulation_value_t> runSimulationKernel(
            const simulation_value_t *k_values,
            const simulation_value_t *invC_values,
            const simulation_value_t *qGen_values,
            int individualsNumber,
            simulation_value_t **returnedMinFinalTemperatures,
            simulation_steps_index_t *returnedLastEquilibriumMoment) override;
    };

}

using conductivity_evaluators::ParallelFEMHeatSimulation;

#endif // PARALLELFEMHEATSIMULATION_H
