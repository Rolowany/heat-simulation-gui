#include <QDebug>

#include <iostream>
#include <vector>
#include <random>
#include <thread>

#include "SimulationRunner.h"
#include "ParallelFDMHeatSimulation.h"
#include "SequentialFDMHeatSimulation.h"
#include "Simulation.h"
#include "Types.h"

SimulationRunner::SimulationRunner(int w, int h, QObject* parent)
    : QObject(parent), m_w(w), m_h(h) {}

void SimulationRunner::setInput(std::vector<simulation_value_t> k,
              std::vector<simulation_value_t> invC,
              std::vector<simulation_value_t> qGen)
{ m_k = std::move(k); m_invC = std::move(invC); m_qGen = std::move(qGen); }

void SimulationRunner::generateRandomValues(double prop,
                                          double k_black, double q_black,
                                          double k_white, double q_white,
                                          double invC_val)
{
    const int n = m_w * m_h;
    if (n <= 0) return;

    m_k.resize(n);
    m_qGen.resize(n);
    m_invC.assign(n, invC_val);

    std::mt19937 gen(m_seed ? *m_seed : std::random_device{}());
    std::uniform_real_distribution<double> dist(0.0, 1.0);

    for (int i = 0; i < n; ++i) {
        if (dist(gen) < prop) {
            m_k[i]    = k_white;
            m_qGen[i] = q_white;
        } else {
            m_k[i]    = k_black;
            m_qGen[i] = q_black;
        }
    }

    for (int y = 0; y < m_h; ++y) {
        for (int x = 0; x < m_w; ++x) {
            int i = y * m_w + x;
            if (x == 0 || x == m_w - 1 || y == 0) {
                m_k[i]    = 0.0;
                m_qGen[i] = 0.0;
            }
        }
    }

    if (m_h > 0 && m_w > 0) {
        int startRowIndex = (m_h - 1) * m_w;
        for (int x = 0; x < m_w; ++x) {
            int i = startRowIndex + x;
            if (i > startRowIndex + m_w / 3 and i < startRowIndex + m_w * 2 / 3) {
                m_invC[i] = 0.0;
                m_qGen[i] = 0.0;
            }else {
                m_k[i]    = 0.0;
                m_qGen[i] = 0.0;
            }
        }
    }
}

const std::vector<simulation_value_t> & SimulationRunner::getQGen() const {
    return m_qGen;
}

const std::vector<simulation_value_t> & SimulationRunner::getK() const {
    return m_k;
}

const std::vector<simulation_value_t> & SimulationRunner::getInvC() const {
    return m_invC;
}

void SimulationRunner::setKnownMaxT(std::optional<double> maxT) {
    m_knownMaxT = maxT;
}

void SimulationRunner::setSeed(std::optional<std::uint32_t> seed) {
    m_seed = seed;
}

void SimulationRunner::setParams(const conductivity_evaluators::SimulationParams& params) {
    m_params = params;
}

void SimulationRunner::setMinFrameInterval(std::chrono::milliseconds interval) {
    m_minFrameInterval = interval;
}

void SimulationRunner::run()
{
    const double maxT = m_knownMaxT ? *m_knownMaxT : evaluate();

    emit initialEvaluationReady(maxT);

    conductivity_evaluators::SequentialFDMHeatSimulation sim(m_h, m_w, m_params);

    simulation_value_t* finalTs = nullptr;
    simulation_steps_index_t eq = 0;
    m_stop = false;

    auto onFrame = [this, lastFrameTime = std::chrono::steady_clock::now()](
                       simulation_steps_index_t step,
                       const std::vector<simulation_value_t>& temps) mutable -> bool
    {
        if (m_stop) return false;

        if (step % m_frameEvery == 0) {
            emit frameReady(int(step), temps);

            auto now = std::chrono::steady_clock::now();

            const auto targetFrameInterval = m_minFrameInterval;

            auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(now - lastFrameTime);

            if (elapsed < targetFrameInterval) {
                std::this_thread::sleep_for(targetFrameInterval - elapsed);
            }

            lastFrameTime = std::chrono::steady_clock::now();
        }
        return !m_stop;
    };

    sim.evaluateSystemLayout(m_k.data(), m_invC.data(), m_qGen.data(),
                             &finalTs, &eq, onFrame);

    delete[] finalTs;
    emit finished();
}

void SimulationRunner::stop() {
    m_stop = true;
}

double SimulationRunner::evaluate() {
    conductivity_evaluators::ParallelFDMHeatSimulation sim(m_h, m_w, m_params);

    simulation_value_t* finalTs = nullptr;
    simulation_steps_index_t eq = 0;

    return -sim.evaluateGeneration(m_k.data(), m_invC.data(), m_qGen.data(), 1).at(0);
}

void SimulationRunner::setFrameEvery(int val) {
    m_frameEvery = val;
}
