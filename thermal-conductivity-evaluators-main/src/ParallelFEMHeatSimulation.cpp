#include "ParallelFEMHeatSimulation.h"

namespace conductivity_evaluators
{

    // TODO: implement (build the program, query work group sizes)
    ParallelFEMHeatSimulation::ParallelFEMHeatSimulation(int boardHeight, int boardWidth, const SimulationParams &params)
        : ParallelSimulation(boardHeight, boardWidth, params)
    {
    }

    // TODO: implement (load the FEM kernel source and call compileProgram())
    void ParallelFEMHeatSimulation::buildProgram()
    {
    }

    // TODO: implement
    std::vector<simulation_value_t> ParallelFEMHeatSimulation::runSimulationKernel(
        const simulation_value_t *k_values,
        const simulation_value_t *invC_values,
        const simulation_value_t *qGen_values,
        int individualsNumber,
        simulation_value_t **returnedMinFinalTemperatures,
        simulation_steps_index_t *returnedLastEquilibriumMoment)
    {
        return {};
    }

}
