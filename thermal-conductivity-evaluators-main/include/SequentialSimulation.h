#ifndef SEQUENTIALSIMULATION_H
#define SEQUENTIALSIMULATION_H

#include <functional>
#include <vector>
#include "Simulation.h"

namespace conductivity_evaluators
{

    using FrameCallback = std::function<bool(simulation_steps_index_t, const std::vector<simulation_value_t> &)>;

    // Abstract base for single-threaded CPU simulations.
    // evaluateGeneration() is implemented here as a loop over individuals;
    // concrete discretizations (FDM, FEM) only implement evaluateSystemLayout().
    class SequentialSimulation : public Simulation
    {
    public:
        SequentialSimulation(int boardHeight, int boardWidth, const SimulationParams &params = SimulationParams{})
            : Simulation(boardHeight, boardWidth, params) {};

        // Simulates a single individual. Returns -maxT (the fitness).
        // onFrame is called after every step; returning false stops the simulation.
        virtual simulation_value_t evaluateSystemLayout(
            const simulation_value_t *k,
            const simulation_value_t *invC,
            const simulation_value_t *qGen,
            simulation_value_t **returnedFinalTemperatures = NULL,
            simulation_steps_index_t *returnedEquilibriumMoment = NULL,
            const FrameCallback onFrame = nullptr) = 0;

        std::vector<simulation_value_t> evaluateGeneration(
            const simulation_value_t *k_values,
            const simulation_value_t *invC_values,
            const simulation_value_t *qGen_values,
            int individualsNumber,
            simulation_value_t *minFinalTemperatures = NULL,
            simulation_steps_index_t *lastEquilibriumMoment = NULL) override;
    };

}

using conductivity_evaluators::SequentialSimulation;

#endif // SEQUENTIALSIMULATION_H
