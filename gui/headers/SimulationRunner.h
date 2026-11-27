// SimulationRunner.h
#pragma once
#include <QObject>
#include <QMetaType>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <optional>
#include <vector>
#include "Simulation.h"

class SimulationRunner : public QObject {
    Q_OBJECT
public:
    SimulationRunner(int w, int h, QObject* parent = nullptr);
    void setInput(std::vector<simulation_value_t> k,
                  std::vector<simulation_value_t> invC,
                  std::vector<simulation_value_t> qGen);
    void generateRandomValues(double prop,
                          double k_black = 10.0, double q_black = 0.0,
                          double k_white = 0.5,  double q_white = 100.0,
                          double invC_val = 0.5);
    const std::vector<simulation_value_t>& getQGen() const;
    const std::vector<simulation_value_t>& getK() const;
    const std::vector<simulation_value_t>& getInvC() const;

    // If set, run() skips the (expensive) initial evaluation and reports this value.
    void setKnownMaxT(std::optional<double> maxT);

    // Fixed seed for generateRandomValues (reproducible layouts); unset = random.
    void setSeed(std::optional<std::uint32_t> seed);
    // Parameters for both the initial evaluation and the run (e.g. fewer steps in tests).
    void setParams(const conductivity_evaluators::SimulationParams& params);
    // Minimum time between emitted frames (UI throttle). 0 disables it.
    void setMinFrameInterval(std::chrono::milliseconds interval);
public slots:
    void run();
    void stop();
    double evaluate();
    void setFrameEvery(int val);

    signals:
        void frameReady(int step, std::vector<double> temps);
        void initialEvaluationReady(double maxT);
        void finished();

private:
    int m_w, m_h;
    std::atomic<int> m_frameEvery{10};
    std::optional<double> m_knownMaxT;
    std::optional<std::uint32_t> m_seed;
    conductivity_evaluators::SimulationParams m_params{};
    std::chrono::milliseconds m_minFrameInterval{30};
    std::atomic<bool> m_stop{false};
    std::vector<simulation_value_t> m_k, m_invC, m_qGen;
};