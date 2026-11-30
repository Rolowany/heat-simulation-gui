#include <cmath>
#include "SequentialFEMHeatSimulation.h"

namespace conductivity_evaluators
{
simulation_value_t SequentialFEMHeatSimulation::evaluateSystemLayout(
        const simulation_value_t *k,
        const simulation_value_t *invC,
        const simulation_value_t *qGen,
        simulation_value_t **returnedFinalTemperatures,
        simulation_steps_index_t *returnedEquilibriumMoment,
        const FrameCallback onFrame)
    {
        const int H = boardHeight;          // pixels = elements
        const int W = boardWidth;
        const int NW = W + 1;               // nodes per row
        const int nNodes = (H + 1) * NW;
        const simulation_value_t h = 1;     // pixel size; the FDM code implicitly used h = 1

        auto node = [NW](int r, int c) { return r * NW + c; };
        auto cell = [W](int r, int c) { return r * W + c; };

        // Element-to-node map, counter-clockwise: (r,c) (r,c+1) (r+1,c+1) (r+1,c)
        auto elementDofs = [&](int r, int c, int dofs[4]) {
            dofs[0] = node(r, c);
            dofs[1] = node(r, c + 1);
            dofs[2] = node(r + 1, c + 1);
            dofs[3] = node(r + 1, c);
        };

        // Q4 conductivity matrix of a square pixel for k = 1, already divided by 6.
        // (In 2D it does not depend on h.)
        static const simulation_value_t Kref[4][4] = {
            { 4.0 / 6, -1.0 / 6, -2.0 / 6, -1.0 / 6},
            {-1.0 / 6,  4.0 / 6, -1.0 / 6, -2.0 / 6},
            {-2.0 / 6, -1.0 / 6,  4.0 / 6, -1.0 / 6},
            {-1.0 / 6, -2.0 / 6, -1.0 / 6,  4.0 / 6}};

        std::vector<simulation_value_t> mass(nNodes, 0);     // lumped M (diagonal)
        std::vector<simulation_value_t> load(nNodes, 0);     // F from qGen
        std::vector<simulation_value_t> gersh(nNodes, 0);    // sum_j |K_ij| for the stability check
        std::vector<simulation_value_t> startSum(nNodes, 0);
        std::vector<int>                startCnt(nNodes, 0);
        std::vector<simulation_value_t> fixedSum(nNodes, 0); // border pixels -> fixed nodes
        std::vector<int>                fixedCnt(nNodes, 0);
        std::vector<char>               touchesDrain(nNodes, 0);

        for (int r = 0; r < H; ++r)
        {
            for (int c = 0; c < W; ++c)
            {
                const int e = cell(r, c);
                int dofs[4];
                elementDofs(r, c, dofs);

                for (int a = 0; a < 4; ++a)
                {
                    startSum[dofs[a]] += startTemperatures[e];
                    startCnt[dofs[a]] += 1;
                }

                if (invC[e] == 0)
                {
                    for (int a = 0; a < 4; ++a) touchesDrain[dofs[a]] = 1;
                    continue;
                }

                const bool border = (r == 0 || r == H - 1 || c == 0 || c == W - 1);

                const simulation_value_t capacity = 1 / invC[e];
                for (int a = 0; a < 4; ++a)
                {
                    mass[dofs[a]]  += capacity  * h * h / 4;   // lumped capacity
                    load[dofs[a]]  += qGen[e]   * h * h / 4;   // lumped heat source
                    gersh[dofs[a]] += k[e] * 8.0 / 6;          // sum_b |Kref[a][b]| = 8/6
                    if (border)
                    {
                        fixedSum[dofs[a]] += startTemperatures[e];
                        fixedCnt[dofs[a]] += 1;
                    }
                }
            }
        }

        std::vector<simulation_value_t> T(nNodes);
        std::vector<simulation_value_t> invMass(nNodes, 0);
        simulation_value_t dtCritical = INFINITY;

        for (int n = 0; n < nNodes; ++n)
        {
            if (touchesDrain[n])
            {
                T[n] = drainTemperature;                // fixed, invMass stays 0
            }
            else if (fixedCnt[n] > 0)
            {
                T[n] = fixedSum[n] / fixedCnt[n];       // fixed outer boundary
            }
            else
            {
                T[n] = startSum[n] / startCnt[n];
                if (mass[n] > 0)
                {
                    invMass[n] = 1 / mass[n];
                    if (gersh[n] > 0)
                        dtCritical = std::min(dtCritical, 2 * mass[n] / gersh[n]);
                }
            }
        }

        if (delta_time > dtCritical)
        {
            std::fprintf(stderr,
                "FEM: delta_time = %g exceeds the stability bound %g, results may blow up\n",
                (double)delta_time, (double)dtCritical);
        }

        std::vector<simulation_value_t> residual(nNodes);              // F - K T
        std::vector<simulation_value_t> pixelTs(H * W);                // for onFrame / output
        simulation_value_t maxT = startTemperatures[0];

        auto nodesToPixels = [&]() {
            for (int r = 0; r < H; ++r)
                for (int c = 0; c < W; ++c)
                {
                    int dofs[4];
                    elementDofs(r, c, dofs);
                    pixelTs[cell(r, c)] =
                        (T[dofs[0]] + T[dofs[1]] + T[dofs[2]] + T[dofs[3]]) / 4;
                }
        };

        for (int i = 0; i < simulationSteps; i++)
        {
            // residual = F - K T, assembled element by element (matrix-free)
            std::copy(load.begin(), load.end(), residual.begin());

            for (int r = 0; r < H; ++r)
            {
                for (int c = 0; c < W; ++c)
                {
                    const int e = cell(r, c);
                    if (invC[e] == 0 || k[e] == 0) continue;   // drain / insulator: no conduction

                    int dofs[4];
                    elementDofs(r, c, dofs);
                    const simulation_value_t Tl[4] = {T[dofs[0]], T[dofs[1]], T[dofs[2]], T[dofs[3]]};

                    for (int a = 0; a < 4; ++a)
                    {
                        simulation_value_t KT = 0;
                        for (int b = 0; b < 4; ++b) KT += Kref[a][b] * Tl[b];
                        residual[dofs[a]] -= k[e] * KT;
                    }
                }
            }

            // explicit update; fixed nodes have invMass = 0 and never change
            for (int n = 0; n < nNodes; ++n)
            {
                if (invMass[n] == 0) continue;

                const simulation_value_t oldT = T[n];
                const simulation_value_t temperatureIncrease = delta_time * invMass[n] * residual[n];
                T[n] += temperatureIncrease;

                const simulation_value_t errorDenominator = std::max(std::fabs(oldT), std::fabs(T[n]));
                if (returnedEquilibriumMoment != NULL && errorDenominator != 0 &&
                    std::fabs(temperatureIncrease / errorDenominator) >= ETA)
                {
                    *returnedEquilibriumMoment = i;
                }
                maxT = std::max(maxT, T[n]);
            }

            if (onFrame)
            {
                nodesToPixels();
                if (!onFrame(i, pixelTs)) break;   // caller requested stop
            }
        }

        if (returnedFinalTemperatures != NULL)
        {
            nodesToPixels();
            simulation_value_t *outputTs = new simulation_value_t[H * W];
            std::copy(pixelTs.begin(), pixelTs.end(), outputTs);
            *returnedFinalTemperatures = outputTs;
        }

        return -maxT;
    }

}
