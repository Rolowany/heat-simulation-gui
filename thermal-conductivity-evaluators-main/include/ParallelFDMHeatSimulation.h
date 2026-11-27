#ifndef PARALLELFDMHEATSIMULATION_H
#define PARALLELFDMHEATSIMULATION_H

#include <vector>
#include "ParallelSimulation.h"

namespace conductivity_evaluators
{

    // Parallel (OpenCL) heat simulation using the finite difference method.
    class ParallelFDMHeatSimulation : public ParallelSimulation
    {
    public:
        ParallelFDMHeatSimulation(int boardHeight, int boardWidth, const SimulationParams &params = SimulationParams{});

    protected:
        int stripLength, stripsPerColumn;
        size_t kernelMaxWorkGroupSize;

        void buildProgram() override;
        int calculateStripLength(int maxWorkGroupSize);

        std::vector<simulation_value_t> runSimulationKernel(
            const simulation_value_t *k_values,
            const simulation_value_t *invC_values,
            const simulation_value_t *qGen_values,
            int individualsNumber,
            simulation_value_t **returnedMinFinalTemperatures,
            simulation_steps_index_t *returnedLastEquilibriumMoment) override;
    };

}

using conductivity_evaluators::ParallelFDMHeatSimulation;

#endif // PARALLELFDMHEATSIMULATION_H
