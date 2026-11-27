#include <stdexcept>
#include "SimulationFactory.h"
#include "SequentialFDMHeatSimulation.h"
#include "SequentialFEMHeatSimulation.h"
#include "ParallelFDMHeatSimulation.h"
#include "ParallelFEMHeatSimulation.h"

namespace conductivity_evaluators
{

    std::unique_ptr<SequentialSimulation> makeSequentialSimulation(
        DiscretizationMethod method, int boardHeight, int boardWidth, const SimulationParams &params)
    {
        switch (method)
        {
        case DiscretizationMethod::FDM:
            return std::make_unique<SequentialFDMHeatSimulation>(boardHeight, boardWidth, params);
        case DiscretizationMethod::FEM:
            return std::make_unique<SequentialFEMHeatSimulation>(boardHeight, boardWidth, params);
        }
        throw std::invalid_argument("Unknown discretization method");
    }

    std::unique_ptr<ParallelSimulation> makeParallelSimulation(
        DiscretizationMethod method, int boardHeight, int boardWidth, const SimulationParams &params)
    {
        switch (method)
        {
        case DiscretizationMethod::FDM:
            return std::make_unique<ParallelFDMHeatSimulation>(boardHeight, boardWidth, params);
        case DiscretizationMethod::FEM:
            return std::make_unique<ParallelFEMHeatSimulation>(boardHeight, boardWidth, params);
        }
        throw std::invalid_argument("Unknown discretization method");
    }

    std::unique_ptr<Simulation> makeSimulation(
        DiscretizationMethod method, ExecutionBackend backend, int boardHeight, int boardWidth, const SimulationParams &params)
    {
        switch (backend)
        {
        case ExecutionBackend::Sequential:
            return makeSequentialSimulation(method, boardHeight, boardWidth, params);
        case ExecutionBackend::Parallel:
            return makeParallelSimulation(method, boardHeight, boardWidth, params);
        }
        throw std::invalid_argument("Unknown execution backend");
    }

}
