#ifndef PARALLELSIMULATION_H
#define PARALLELSIMULATION_H

#include <string>
#include <vector>
#include "GraphicsUtils.h"
#include "Simulation.h"

namespace conductivity_evaluators
{

    // Abstract base for OpenCL simulations.
    // Owns the OpenCL platform, device, context and program and implements the
    // generic part of evaluateGeneration(). Concrete discretizations (FDM, FEM)
    // provide the kernel (buildProgram) and run it (runSimulationKernel).
    class ParallelSimulation : public Simulation
    {
    public:
        // Selects the platform and device and creates the context.
        // Does NOT build the program - derived constructors must call buildProgram().
        ParallelSimulation(int boardHeight, int boardWidth, const SimulationParams &params = SimulationParams{});
        ~ParallelSimulation() override;

        ParallelSimulation(const ParallelSimulation &) = delete;
        ParallelSimulation &operator=(const ParallelSimulation &) = delete;

        std::vector<simulation_value_t> evaluateGeneration(
            const simulation_value_t *k_values,
            const simulation_value_t *invC_values,
            const simulation_value_t *qGen_values,
            int individualsNumber,
            simulation_value_t *minFinalTemperatures = NULL,
            simulation_steps_index_t *lastEquilibriumMoment = NULL) override;

        // Updates parameters and rebuilds the program (kernel constants depend on them).
        void setSimulationParams(const SimulationParams &params) override;

    protected:
        cl_platform_id platform = nullptr;
        cl_device_id device = nullptr;
        cl_context context = nullptr;
        cl_program program = nullptr;

        // Builds `program` for the current parameters (usually via compileProgram()).
        virtual void buildProgram() = 0;

        // Compiles the given kernel source into `program`, releasing the previous one.
        void compileProgram(const std::string &source);

        // Runs the simulation for all individuals.
        // Returns max temperature per individual; *returnedMinFinalTemperatures must be
        // allocated with new[] (boardHeight * boardWidth) and is released by the caller.
        virtual std::vector<simulation_value_t> runSimulationKernel(
            const simulation_value_t *k_values,
            const simulation_value_t *invC_values,
            const simulation_value_t *qGen_values,
            int individualsNumber,
            simulation_value_t **returnedMinFinalTemperatures,
            simulation_steps_index_t *returnedLastEquilibriumMoment) = 0;
    };

}

using conductivity_evaluators::ParallelSimulation;

#endif // PARALLELSIMULATION_H
