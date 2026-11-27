#include <QtTest>
#include <memory>
#include <vector>

#include "SequentialFDMHeatSimulation.h"

using conductivity_evaluators::SequentialFDMHeatSimulation;
using conductivity_evaluators::SimulationParams;

namespace {

constexpr int kW = 8;
constexpr int kH = 8;

// Simple layout: insulating border, drain in the bottom-row middle, heat source inside.
struct Layout {
    std::vector<simulation_value_t> k, invC, qGen;
    Layout() : k(kW * kH, 1.0), invC(kW * kH, 0.5), qGen(kW * kH, 0.0)
    {
        for (int y = 0; y < kH; ++y)
            for (int x = 0; x < kW; ++x)
                if (x == 0 || x == kW - 1 || y == 0 || y == kH - 1) k[y * kW + x] = 0.0;
        invC[(kH - 1) * kW + kW / 2] = 0.0;      // drain
        k[(kH - 1) * kW + kW / 2] = 1.0;
        qGen[(kH / 2) * kW + kW / 2] = 50.0;      // source
    }
};

SimulationParams params(int steps)
{
    SimulationParams p;
    p.simulationSteps = steps;
    return p;
}

struct Result {
    simulation_value_t value;
    std::vector<simulation_value_t> temps;
};

template <typename Callback>
Result runSim(int steps, Callback cb)
{
    Layout l;
    SequentialFDMHeatSimulation sim(kH, kW, params(steps));
    simulation_value_t* finalTs = nullptr;
    simulation_steps_index_t eq = 0;
    const auto v = sim.evaluateSystemLayout(l.k.data(), l.invC.data(), l.qGen.data(), &finalTs, &eq, cb);
    std::unique_ptr<simulation_value_t[]> owner(finalTs);
    Q_ASSERT(finalTs);
    return {v, std::vector<simulation_value_t>(finalTs, finalTs + kW * kH)};
}

} // namespace

class TstSequentialStop : public QObject {
    Q_OBJECT
private slots:
    void callbackCalledForEveryStep()
    {
        int calls = 0;
        runSim(100, [&](simulation_steps_index_t, const std::vector<simulation_value_t>&) {
            ++calls;
            return true;
        });
        QCOMPARE(calls, 100);
    }

    void returningFalseStopsImmediately()
    {
        const int stopAt = 10;
        int calls = 0;
        simulation_steps_index_t lastStep = -1;
        const Result r = runSim(1000, [&](simulation_steps_index_t step, const std::vector<simulation_value_t>&) {
            ++calls;
            lastStep = step;
            return step < stopAt;
        });
        QCOMPARE(calls, stopAt + 1);
        QCOMPARE(lastStep, stopAt);
        QCOMPARE(r.temps.size(), size_t(kW * kH));   // final temperatures still returned
    }

    void earlyStopResultMatchesShorterRun()
    {
        // Stopping after step N must leave the same state as a run of N+1 steps
        const int n = 20;
        const Result stopped = runSim(1000, [&](simulation_steps_index_t step, const std::vector<simulation_value_t>&) {
            return step < n;
        });
        const Result shorter = runSim(n + 1, nullptr);
        QCOMPARE(stopped.temps, shorter.temps);
        QCOMPARE(stopped.value, shorter.value);
    }

    void alwaysTrueCallbackEqualsNoCallback()
    {
        const Result withCb = runSim(200, [](simulation_steps_index_t, const std::vector<simulation_value_t>&) {
            return true;
        });
        const Result withoutCb = runSim(200, nullptr);
        QCOMPARE(withCb.temps, withoutCb.temps);
        QCOMPARE(withCb.value, withoutCb.value);
    }
};

QTEST_MAIN(TstSequentialStop)
#include "tst_sequential_stop.moc"
