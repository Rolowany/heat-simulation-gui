#include "GraphicsUtils.h"
#include <cstring>
#include <iostream>
#include <CL/cl.h>
#include <vector>
#include <sstream>
#include <chrono>
#include <exception>
#include <utility>
#include "ParallelFDMHeatSimulation.h"
#include <ctime>
#include "simulation_kernel_global_stripped_column_wise.hpp" // makes the std::string_view simulation_kernel_global_stripped_column_wise available

#if defined(__has_include)
#if __has_include("env.h")
#include "env.h"
#endif
#else
#if defined(__GNUC__) || defined(__clang__)
#warning "__has_include is not supported"
#elif defined(_MSC_VER)
#pragma message("__has_include is not supported")
#endif
#endif

// #define KERNEL_DEBUG

namespace conductivity_evaluators
{

    ParallelFDMHeatSimulation::ParallelFDMHeatSimulation(int boardHeight, int boardWidth, const SimulationParams &params) : ParallelSimulation(boardHeight, boardWidth, params)
    {
        cl_int status;

        stripLength = individualHeight;
        stripsPerColumn = 1;

        // ----------------------------------------------------
        // 6. Build Kernel Program
        // ----------------------------------------------------

#ifdef PARALLEL_SIMULATION_BENCHMARK
        std::chrono::time_point<std::chrono::high_resolution_clock> start = std::chrono::high_resolution_clock::now();
#endif

        buildProgram();

        cl_kernel kernel = clCreateKernel(program, "simulate_heat", &status);
        checkKernelCreationErrors(status);

#ifdef PARALLEL_SIMULATION_BENCHMARK
        std::chrono::time_point<std::chrono::high_resolution_clock> stop = std::chrono::high_resolution_clock::now();
        std::cout << "Kernel compilation took " << std::chrono::duration_cast<std::chrono::microseconds>(stop - start).count() << std::endl;
#endif

        status = clGetKernelWorkGroupInfo(kernel, device, CL_KERNEL_WORK_GROUP_SIZE, sizeof(size_t), &kernelMaxWorkGroupSize,
                                          nullptr);
        if (status != CL_SUCCESS)
        {
            std::cout << "Failed to get kernel work group size" << std::endl;
            throw std::runtime_error("clGetKernelWorkGroupInfo error");
        }

        stripLength = calculateStripLength(kernelMaxWorkGroupSize);
        stripsPerColumn = individualHeight / stripLength;

        size_t preferedWorkGroupSizeMultiple;
        status = clGetKernelWorkGroupInfo(kernel, device, CL_KERNEL_PREFERRED_WORK_GROUP_SIZE_MULTIPLE, sizeof(size_t), &preferedWorkGroupSizeMultiple,
                                          nullptr);
        if (status != CL_SUCCESS)
        {
#ifdef PRINT_DEVICE_INFO
            printf("Failed to get CL_KERNEL_PREFERRED_WORK_GROUP_SIZE_MULTIPLE\n");
#endif
        }

        if (individualWidth % preferedWorkGroupSizeMultiple != 0)
        {
            std::cout << "Warning: Width of an individual (which is " << individualWidth << ") is adviced to be a mulltiple of prefered work group size multiple (which is for the device and the kernel " << preferedWorkGroupSizeMultiple << ")." << std::endl;
        }

#ifdef PRINT_DEVICE_INFO
        std::cout << "CL_KERNEL_WORK_GROUP_SIZE: " << kernelMaxWorkGroupSize << std::endl;
        std::cout << "CL_KERNEL_PREFERRED_WORK_GROUP_SIZE_MULTIPLE: " << preferedWorkGroupSizeMultiple << std::endl;
#endif

        clReleaseKernel(kernel);
        buildProgram();
    }

    std::vector<simulation_value_t> ParallelFDMHeatSimulation::runSimulationKernel(
        const simulation_value_t *k_values,
        const simulation_value_t *invC_values,
        const simulation_value_t *qGen_values,
        int individualsNumber,
        simulation_value_t **returnedMinFinalTemperatures,
        simulation_steps_index_t *returnedLastEquilibriumMoment)
    {
        timestamp start, stop;
        const int boardSize = boardHeight * boardWidth;
        const int totalCells = individualsNumber * boardSize;
        std::vector<simulation_value_t> maxTemperatures(individualsNumber);
        const int globalStripsNumber = individualsNumber * individualWidth * stripsPerColumn;
        const int stripsPerIndividual = individualWidth * stripsPerColumn;

        // TODO clCreateCommandQueue is deprecated???
        cl_int status;
        cl_command_queue queue = clCreateCommandQueueWithProperties(context, device, NULL, &status);
        if (status != CL_SUCCESS)
        {
            std::cout << "clCreateCommandQueue failed. Simulation cancelled." << std::endl;
            throw std::runtime_error("Command queue error");
        }

        // ----------------------------------------------------
        // 5. Create Buffers
        // ----------------------------------------------------

#ifdef PARALLEL_SIMULATION_BENCHMARK
        start = std::chrono::high_resolution_clock::now();
#endif

        std::vector<simulation_value_t> startTs(totalCells);
        for (int i = 0; i < individualsNumber; i++)
        {
            std::memcpy(startTs.data() + i * boardSize, startTemperatures, boardSize * sizeof(simulation_value_t));
        }
        cl_mem bufInStartTemperatures = clCreateBuffer(context, CL_MEM_READ_ONLY | CL_MEM_COPY_HOST_PTR,
                                                       totalCells * sizeof(simulation_value_t), (void *)startTs.data(), &status);
        if (status != CL_SUCCESS)
        {
            printf("Start temperatures input buffer allocation failed with status: %i\n", status);
            throw std::runtime_error("Buffer allocation error");
        }

        cl_mem bufK = clCreateBuffer(context, CL_MEM_READ_ONLY | CL_MEM_COPY_HOST_PTR,
                                     totalCells * sizeof(simulation_value_t), (void *)k_values, &status);
        if (status != CL_SUCCESS)
        {
            printf("K values buffer allocation failed with status: %i\n", status);
            throw std::runtime_error("Buffer allocation error");
        }

        cl_mem bufInvC = clCreateBuffer(context, CL_MEM_READ_ONLY | CL_MEM_COPY_HOST_PTR,
                                        totalCells * sizeof(simulation_value_t), (void *)invC_values, &status);
        if (status != CL_SUCCESS)
        {
            printf("InvC values buffer allocation failed with status: %i\n", status);
            throw std::runtime_error("Buffer allocation error");
        }

        cl_mem bufQGen = clCreateBuffer(context, CL_MEM_READ_ONLY | CL_MEM_COPY_HOST_PTR,
                                        totalCells * sizeof(simulation_value_t), (void *)qGen_values, &status);
        if (status != CL_SUCCESS)
        {
            printf("QGen values buffer allocation failed with status: %i\n", status);
            throw std::runtime_error("Buffer allocation error");
        }

        std::vector<simulation_value_t> stripsMaxTs(globalStripsNumber);

        cl_mem bufOutStripMaxTs = clCreateBuffer(context, CL_MEM_WRITE_ONLY,
                                                 stripsMaxTs.size() * sizeof(simulation_value_t), nullptr, &status);
        if (status != CL_SUCCESS)
        {
            printf("Max temperatures output buffer allocation failed with status: %i\n", status);
            throw std::runtime_error("Buffer allocation error");
        }

        std::vector<simulation_value_t> finalTs(totalCells);

        cl_mem bufOutFinalTs = clCreateBuffer(context, CL_MEM_WRITE_ONLY,
                                              finalTs.size() * sizeof(simulation_value_t), nullptr, &status);
        if (status != CL_SUCCESS)
        {
            printf("Min temperatures output buffer allocation failed with status: %i\n", status);
            throw std::runtime_error("Buffer allocation error");
        }

        std::vector<simulation_steps_index_t> stripsEquilibriumMoments(globalStripsNumber);

        cl_mem bufOutStripEquilibriumMoments = clCreateBuffer(context, CL_MEM_WRITE_ONLY,
                                                              stripsEquilibriumMoments.size() * sizeof(simulation_steps_index_t), nullptr, &status);
        if (status != CL_SUCCESS)
        {
            printf("Equilibrium moments output buffer allocation failed with status: %i\n", status);
            throw std::runtime_error("Buffer allocation error");
        }

        cl_mem bufInnerForegoingTemperatures = clCreateBuffer(context, CL_MEM_READ_WRITE,
                                                              totalCells * sizeof(simulation_value_t), nullptr, &status);
        if (status != CL_SUCCESS)
        {
            printf("Foregoing temperatures buffer allocation failed with status: %i\n", status);
            throw std::runtime_error("Buffer allocation error");
        }

        cl_mem bufInnerNewTemperatures = clCreateBuffer(context, CL_MEM_READ_WRITE,
                                                        totalCells * sizeof(simulation_value_t), nullptr, &status);
        if (status != CL_SUCCESS)
        {
            printf("New temperatures buffer allocation failed with status: %i\n", status);
            throw std::runtime_error("Buffer allocation error");
        }

#ifdef KERNEL_DEBUG
        std::vector<simulation_value_t> debug(globalStripsNumber);

        cl_mem bufOutDebug = clCreateBuffer(context, CL_MEM_WRITE_ONLY,
                                            globalStripsNumber * sizeof(simulation_value_t), nullptr, &status);

        if (status != CL_SUCCESS)
        {
            std::cout << "Debug output buffer allocation failed with status: " << status << std::endl;
        }
#endif

#ifdef PARALLEL_SIMULATION_BENCHMARK
        stop = std::chrono::high_resolution_clock::now();
        std::cout << "Data copying took " << std::chrono::duration_cast<std::chrono::microseconds>(stop - start).count() << std::endl;
#endif

        cl_kernel kernel = clCreateKernel(program, "simulate_heat", &status);
        checkKernelCreationErrors(status);

        // ----------------------------------------------------
        // 7. Set Kernel Arguments
        // ----------------------------------------------------
        int arg_index = 0;
        clSetKernelArg(kernel, arg_index++, sizeof(cl_mem), &bufInStartTemperatures);
        clSetKernelArg(kernel, arg_index++, sizeof(cl_mem), &bufOutStripMaxTs);
        clSetKernelArg(kernel, arg_index++, sizeof(cl_mem), &bufOutFinalTs);
        clSetKernelArg(kernel, arg_index++, sizeof(cl_mem), &bufOutStripEquilibriumMoments);
        clSetKernelArg(kernel, arg_index++, sizeof(cl_mem), &bufInnerForegoingTemperatures);
        clSetKernelArg(kernel, arg_index++, sizeof(cl_mem), &bufInnerNewTemperatures);
        clSetKernelArg(kernel, arg_index++, sizeof(cl_mem), &bufK);
        clSetKernelArg(kernel, arg_index++, sizeof(cl_mem), &bufInvC);
        clSetKernelArg(kernel, arg_index++, sizeof(cl_mem), &bufQGen);

#ifdef KERNEL_DEBUG
        clSetKernelArg(kernel, arg_index++, sizeof(cl_mem), &bufOutDebug);
        std::cout << "Debug kernel arg set" << std::endl;
#endif

        // ----------------------------------------------------
        // 8. Launch Kernel
        // ----------------------------------------------------

#ifdef PARALLEL_SIMULATION_BENCHMARK
        start = std::chrono::high_resolution_clock::now();
#endif

        size_t globalSize[2] = {(size_t)stripsPerColumn, (size_t)individualsNumber * individualWidth}; // in multiple dimensions (here a single one only)
        size_t work_group_size[2] = {(size_t)stripsPerColumn, (size_t)individualWidth};

        status = clEnqueueNDRangeKernel(queue, kernel, 2, nullptr,
                                        globalSize, work_group_size, 0, nullptr, nullptr);
        checkEnqueueNDRangeErrors(status);
        if (status != CL_SUCCESS)
        {
            std::cout << "EnqueueNDRange failed with status: " << status << std::endl;
        }

        clFinish(queue); // sychronizes

#ifdef PARALLEL_SIMULATION_BENCHMARK
        stop = std::chrono::high_resolution_clock::now();
        std::cout << "Kernel execution took " << std::chrono::duration_cast<std::chrono::microseconds>(stop - start).count()
                  << std::endl;
#endif

        // ----------------------------------------------------
        // 9. Read Back Results
        // ----------------------------------------------------

#ifdef PARALLEL_SIMULATION_BENCHMARK
        start = std::chrono::high_resolution_clock::now();
#endif
        status = clEnqueueReadBuffer(queue, bufOutStripMaxTs, CL_TRUE, 0, stripsMaxTs.size() * sizeof(simulation_value_t),
                                     stripsMaxTs.data(),
                                     0, nullptr, nullptr);
        checkBufferReadErrors(status, "max temperatures");

        status = clEnqueueReadBuffer(queue, bufOutFinalTs, CL_TRUE, 0, finalTs.size() * sizeof(simulation_value_t),
                                     finalTs.data(),
                                     0, nullptr, nullptr);
        checkBufferReadErrors(status, "final temperatures");

        status = clEnqueueReadBuffer(queue, bufOutStripEquilibriumMoments, CL_TRUE, 0, stripsEquilibriumMoments.size() * sizeof(simulation_steps_index_t),
                                     stripsEquilibriumMoments.data(),
                                     0, nullptr, nullptr);
        checkBufferReadErrors(status, "equilibrium moments temperatures");

#ifdef PARALLEL_SIMULATION_BENCHMARK
        stop = std::chrono::high_resolution_clock::now();
        std::cout << "Reading kernel results took " << std::chrono::duration_cast<std::chrono::microseconds>(stop - start).count() << std::endl;
#endif

#ifdef KERNEL_DEBUG
        clEnqueueReadBuffer(queue, bufOutDebug, CL_TRUE, 0, debug.size() * sizeof(simulation_value_t), debug.data(),
                            0, nullptr, nullptr);

        for (int i = 0; i < individualsNumber; ++i)
        {
            std::cout << "DEBUG Individual: " << i << std::endl;
            for (int stripRow = 0; stripRow < stripsPerColumn; stripRow++)
            {
                for (int column = 0; column < individualWidth; column++)
                {
                    std::cout << debug[i * stripsPerIndividual + stripRow * individualWidth + column] << " ";
                }
                std::cout << std::endl;
            }
            std::cout << std::endl;
        }
#endif

        // ----------------------------------------------------
        // 10. Aggregate results
        // ----------------------------------------------------

#ifdef DEBUG
        for (int i = 0; i < individualsNumber; ++i)
        {
            std::cout << "Max temperatures inside strips for individual: " << i << std::endl;

            for (int stripRow = 0; stripRow < stripsPerColumn; stripRow++)
            {
                for (int column = 0; column < individualWidth; column++)
                {
                    std::cout << debug[i * stripsPerIndividual + stripRow * individualWidth + column] << " ";
                }
                std::cout << std::endl;
            }
            std::cout << std::endl;
        }
#endif
#ifdef PARALLEL_SIMULATION_BENCHMARK
        start = std::chrono::high_resolution_clock::now();
#endif
        // aggregate obtained parameters
        simulation_value_t *minTemperatures = new simulation_value_t[boardSize];
        std::memcpy(minTemperatures, finalTs.data(), boardSize * sizeof(simulation_value_t));

        simulation_steps_index_t lastEquilibriumMoment = stripsEquilibriumMoments[0];
        for (int i = 0; i < individualsNumber; ++i)
        {
            int passedIndividualsStrips = i * stripsPerIndividual;
            simulation_value_t maxT = stripsMaxTs[passedIndividualsStrips];
            for (int stripIndex = 0; stripIndex < stripsPerIndividual; ++stripIndex)
            {
                simulation_value_t checkedT = stripsMaxTs[passedIndividualsStrips + stripIndex];
                maxT = std::max(maxT, checkedT);
                lastEquilibriumMoment = std::min(lastEquilibriumMoment, stripsEquilibriumMoments[passedIndividualsStrips + stripIndex]);
            }
            maxTemperatures[i] = maxT;

            int passedIndividualsCells = i * boardSize;
            for (int cellIndex = 0; cellIndex < boardSize; cellIndex++)
            {
                minTemperatures[cellIndex] = std::min(minTemperatures[cellIndex], finalTs[passedIndividualsCells + cellIndex]);
            }
        }
#ifdef PARALLEL_SIMULATION_BENCHMARK
        std::cout << "Finding equilibrium took: " << lastEquilibriumMoment << " steps" << std::endl;
        stop = std::chrono::high_resolution_clock::now();
        std::cout << "Finding individuals maxima took " << std::chrono::duration_cast<std::chrono::microseconds>(stop - start).count() << std::endl;
#endif

#ifdef DEBUG
        std::cout << "Found maximum temperatures: ";
        for (double f : maxTemperatures)
            std::cout << f << " ";
        std::cout << std::endl;
#endif

        // ----------------------------------------------------
        // 11. Cleanup
        // ----------------------------------------------------

#ifdef PARALLEL_SIMULATION_BENCHMARK
        start = std::chrono::high_resolution_clock::now();
#endif
        clReleaseMemObject(bufInStartTemperatures);
        clReleaseMemObject(bufK);
        clReleaseMemObject(bufInvC);
        clReleaseMemObject(bufQGen);
        clReleaseMemObject(bufOutStripMaxTs);
        clReleaseMemObject(bufOutFinalTs);
        clReleaseMemObject(bufOutStripEquilibriumMoments);
        clReleaseMemObject(bufInnerForegoingTemperatures);
        clReleaseMemObject(bufInnerNewTemperatures);
#ifdef KERNEL_DEBUG
        clReleaseMemObject(bufOutDebug);
#endif
        clReleaseKernel(kernel);
        clReleaseCommandQueue(queue);

#ifdef PARALLEL_SIMULATION_BENCHMARK
        stop = std::chrono::high_resolution_clock::now();
        std::cout << "Releasing kernel took " << std::chrono::duration_cast<std::chrono::microseconds>(stop - start).count() << std::endl;
#endif

        *returnedMinFinalTemperatures = minTemperatures;
        *returnedLastEquilibriumMoment = lastEquilibriumMoment;
        return maxTemperatures;
    }

    void ParallelFDMHeatSimulation::buildProgram()
    {
        std::string source = loadKernel(
            kernels::simulation_kernel_global_stripped_column_wise,
            simulationSteps,
            ETA,
            delta_time,
            drainTemperature,
            boardHeight, boardWidth, stripLength);
        compileProgram(source);
    }

    int ParallelFDMHeatSimulation::calculateStripLength(int maxWorkGroupSize)
    {
        std::cout << "DEBUG ParallelSim: H=" << individualHeight
                  << ", W=" << individualWidth
                  << ", MaxWG=" << maxWorkGroupSize << std::endl;

        for (int i = 1; i <= individualHeight; i++)
        {
            if (individualHeight % i == 0)
            {
                if ((individualHeight / i) * individualWidth <= maxWorkGroupSize)
                    return i;
            }
        }
        throw std::runtime_error("This line of code should be unreachable");
    }

}
