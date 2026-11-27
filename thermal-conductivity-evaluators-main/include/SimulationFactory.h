#ifndef SIMULATIONFACTORY_H
#define SIMULATIONFACTORY_H

#include <memory>
#include "Simulation.h"
#include "SequentialSimulation.h"
#include "ParallelSimulation.h"

namespace conductivity_evaluators
{

    // Creates a simulation for the given discretization method and execution backend.
    std::unique_ptr<Simulation> makeSimulation(
        DiscretizationMethod method,
        ExecutionBackend backend,
        int boardHeight, int boardWidth,
        const SimulationParams &params = SimulationParams{});

    // Sequential simulations additionally expose evaluateSystemLayout() with a frame callback.
    std::unique_ptr<SequentialSimulation> makeSequentialSimulation(
        DiscretizationMethod method,
        int boardHeight, int boardWidth,
        const SimulationParams &params = SimulationParams{});

    std::unique_ptr<ParallelSimulation> makeParallelSimulation(
        DiscretizationMethod method,
        int boardHeight, int boardWidth,
        const SimulationParams &params = SimulationParams{});

}

using conductivity_evaluators::makeParallelSimulation;
using conductivity_evaluators::makeSequentialSimulation;
using conductivity_evaluators::makeSimulation;

#endif // SIMULATIONFACTORY_H
