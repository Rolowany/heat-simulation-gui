#include <chrono>
#include <iostream>
#include <stdexcept>
#include <vector>
#include "ParallelSimulation.h"

#if defined(__has_include)
#if __has_include("env.h")
#include "env.h"
#endif
#endif

namespace conductivity_evaluators
{

    ParallelSimulation::ParallelSimulation(int boardHeight, int boardWidth, const SimulationParams &params) : Simulation(boardHeight, boardWidth, params)
    {
        // ----------------------------------------------------
        // 2. Platform
        // ----------------------------------------------------
        cl_int status;
        cl_uint numPlatforms = 0;
        status = clGetPlatformIDs(0, nullptr, &numPlatforms);
        if (numPlatforms == 0)
        {
            std::cout << "No platforms found..." << std::endl;
            throw std::runtime_error("Platform not found error");
        }

        std::vector<cl_platform_id> platforms(numPlatforms);
        status = clGetPlatformIDs(numPlatforms, platforms.data(), nullptr);

        platform = platforms[0];

        char platform_name[512];
        size_t name_len;
        clGetPlatformInfo(platforms[0], CL_PLATFORM_NAME, sizeof(platform_name), platform_name, &name_len);

        // ----------------------------------------------------
        // 3. Device (try GPU, fallback to CPU)
        // ----------------------------------------------------
#ifdef PREFERRED_DEVICE_GPU
        device = getDevice(platform, CL_DEVICE_TYPE_GPU, CL_DEVICE_TYPE_CPU);
#else
        device = getDevice(platform, CL_DEVICE_TYPE_CPU, CL_DEVICE_TYPE_GPU);
#endif

        // ----------------------------------------------------
        // 4. Context + Command Queue
        // ----------------------------------------------------
        context = clCreateContext(nullptr, 1, &device, nullptr, nullptr, &status);
        checkContextCreationErrors(status);

#ifdef PRINT_DEVICE_INFO
        printf("Platform: %s\n", platform_name);
        printDeviceInfo(device);
#endif
    }

    ParallelSimulation::~ParallelSimulation()
    {
        if (program != nullptr)
            clReleaseProgram(program);
        if (context != nullptr)
            clReleaseContext(context);
    }

    std::vector<simulation_value_t> ParallelSimulation::evaluateGeneration(
        const simulation_value_t *k_values,
        const simulation_value_t *invC_values,
        const simulation_value_t *qGen_values,
        int individualsNumber,
        simulation_value_t *minFinalTemperatures,
        simulation_steps_index_t *lastEquilibriumMoment)
    {
#ifdef BENCHMARK
        std::chrono::time_point<std::chrono::high_resolution_clock> start = std::chrono::high_resolution_clock::now();
#endif

        if (individualsNumber <= 0)
        {
            std::cout << "evaluateGeneration() received an empty list of solutions..." << std::endl;
            return std::vector<simulation_value_t>(0);
        }

        simulation_value_t *minTs = nullptr;
        simulation_steps_index_t eqMoment = 0;
        std::vector<simulation_value_t> maxTs = runSimulationKernel(k_values, invC_values, qGen_values, individualsNumber, &minTs, &eqMoment);

        if (minFinalTemperatures != NULL && minTs != nullptr)
        {
            for (int cellIndex = 0; cellIndex < boardHeight * boardWidth; cellIndex++)
            {
                minFinalTemperatures[cellIndex] = minTs[cellIndex];
            }
        }

        if (lastEquilibriumMoment != NULL)
        {
            *lastEquilibriumMoment = eqMoment;
        }
        delete[] minTs;

        for (simulation_value_t &temperature : maxTs)
        {
            temperature *= -1;
        }
#ifdef BENCHMARK
        std::chrono::time_point<std::chrono::high_resolution_clock> stop = std::chrono::high_resolution_clock::now();
        std::cout << "BENCHMARK: generation evaluation took "
                  << std::chrono::duration_cast<std::chrono::microseconds>(stop - start).count()
                  << " microseconds" << std::endl;
#endif
        return maxTs;
    }

    void ParallelSimulation::setSimulationParams(const SimulationParams &params)
    {
        Simulation::setSimulationParams(params);
        buildProgram();
    }

    void ParallelSimulation::compileProgram(const std::string &source)
    {
        if (source.length() == 0)
        {
            std::cout << "Simulation kernel not loaded " << std::endl;
            throw std::runtime_error("Load error");
        }

        if (program != nullptr)
        {
            clReleaseProgram(program);
            program = nullptr;
        }

        const char *src = source.c_str();
        cl_int status;

        program = clCreateProgramWithSource(context, 1, &src, nullptr, &status);
        if (status != CL_SUCCESS)
        {
            std::cout << "Program creation from source failed with status: " << status << std::endl;
        }

        status = clBuildProgram(program, 1, &device, nullptr, nullptr, nullptr);

        if (status != CL_SUCCESS)
        {
            std::cerr << "Program build failed with status: " << status << std::endl;
            size_t logSize = 0;
            clGetProgramBuildInfo(program, device, CL_PROGRAM_BUILD_LOG, 0, nullptr, &logSize);
            std::vector<char> log(logSize);
            clGetProgramBuildInfo(program, device, CL_PROGRAM_BUILD_LOG, logSize, log.data(), nullptr);
            std::cout << "Build error:\n"
                      << log.data() << "\n";
            throw std::runtime_error("Build error");
        }
    }

}
