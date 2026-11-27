#include <QtTest>
#include <QThread>
#include <memory>

#include "SimulationRunner.h"

namespace {

// Runs a SimulationRunner on its own QThread exactly like MainWindow does,
// and always stops/joins the thread on destruction (also when a test fails).
struct ThreadedRunner {
    QThread thread;
    SimulationRunner* runner;   // deleted via deleteLater when the thread finishes
    std::unique_ptr<QSignalSpy> frames, initial, finished;

    ThreadedRunner(int w, int h, int steps, int frameEvery,
                   std::chrono::milliseconds minFrameInterval = std::chrono::milliseconds(0))
        : runner(new SimulationRunner(w, h))
    {
        conductivity_evaluators::SimulationParams params;
        params.simulationSteps = steps;

        runner->setSeed(1234);
        runner->generateRandomValues(0.3);
        runner->setParams(params);
        runner->setKnownMaxT(42.0);          // skip the OpenCL evaluation
        runner->setFrameEvery(frameEvery);
        runner->setMinFrameInterval(minFrameInterval);

        frames   = std::make_unique<QSignalSpy>(runner, &SimulationRunner::frameReady);
        initial  = std::make_unique<QSignalSpy>(runner, &SimulationRunner::initialEvaluationReady);
        finished = std::make_unique<QSignalSpy>(runner, &SimulationRunner::finished);

        runner->moveToThread(&thread);
        QObject::connect(&thread, &QThread::started, runner, &SimulationRunner::run);
        QObject::connect(runner, &SimulationRunner::finished, &thread, &QThread::quit);
        QObject::connect(&thread, &QThread::finished, runner, &QObject::deleteLater);
    }

    void start() { thread.start(); }

    ~ThreadedRunner()
    {
        if (thread.isRunning()) {
            runner->stop();
            thread.quit();
            thread.wait();
        }
    }
};

int frameStep(const QSignalSpy& spy, int i) { return spy.at(i).at(0).toInt(); }

} // namespace

class TstSimulationRunner : public QObject {
    Q_OBJECT
private slots:
    // ---------- generateRandomValues ----------

    void layoutHasCorrectSizes()
    {
        SimulationRunner r(13, 7);
        r.setSeed(1);
        r.generateRandomValues(0.25);
        QCOMPARE(r.getK().size(),    size_t(13 * 7));
        QCOMPARE(r.getInvC().size(), size_t(13 * 7));
        QCOMPARE(r.getQGen().size(), size_t(13 * 7));
    }

    void bordersAreInsulating()
    {
        const int w = 30, h = 20;
        SimulationRunner r(w, h);
        r.setSeed(2);
        r.generateRandomValues(0.5);
        const auto& k = r.getK();
        const auto& q = r.getQGen();

        for (int y = 0; y < h; ++y) {
            for (int x = 0; x < w; ++x) {
                if (x == 0 || x == w - 1 || y == 0) {
                    const int i = y * w + x;
                    QVERIFY2(k[i] == 0.0 && q[i] == 0.0,
                             qPrintable(QString("border cell (%1,%2) not insulating").arg(x).arg(y)));
                }
            }
        }
    }

    void bottomRowHasDrainInMiddleThird()
    {
        const int w = 30, h = 20;
        SimulationRunner r(w, h);
        r.setSeed(3);
        r.generateRandomValues(0.5);
        const auto& k = r.getK();
        const auto& invC = r.getInvC();
        const auto& q = r.getQGen();

        const int row = (h - 1) * w;
        for (int x = 0; x < w; ++x) {
            const int i = row + x;
            QCOMPARE(q[i], 0.0);
            const bool drain = x > w / 3 && x < w * 2 / 3;
            if (drain) {
                QVERIFY2(invC[i] == 0.0, qPrintable(QString("x=%1 should be a drain").arg(x)));
            } else {
                QVERIFY2(k[i] == 0.0 && invC[i] != 0.0,
                         qPrintable(QString("x=%1 should be an insulator").arg(x)));
            }
        }
    }

    void extremeProportions_data()
    {
        QTest::addColumn<double>("prop");
        QTest::addColumn<double>("expectedK");
        QTest::addColumn<double>("expectedQ");
        QTest::newRow("all black") << 0.0 << 10.0 << 0.0;    // k_black, q_black
        QTest::newRow("all white") << 1.0 << 0.5  << 100.0;  // k_white, q_white
    }

    void extremeProportions()
    {
        QFETCH(double, prop);
        QFETCH(double, expectedK);
        QFETCH(double, expectedQ);

        const int w = 20, h = 20;
        SimulationRunner r(w, h);
        r.setSeed(4);
        r.generateRandomValues(prop);
        for (int y = 1; y < h - 1; ++y) {
            for (int x = 1; x < w - 1; ++x) {
                const int i = y * w + x;
                QCOMPARE(r.getK()[i], expectedK);
                QCOMPARE(r.getQGen()[i], expectedQ);
            }
        }
    }

    void proportionIsRespectedStatistically()
    {
        const int w = 200, h = 200;
        SimulationRunner r(w, h);
        r.setSeed(5);
        r.generateRandomValues(0.25);

        int white = 0, total = 0;
        for (int y = 1; y < h - 1; ++y) {
            for (int x = 1; x < w - 1; ++x) {
                ++total;
                if (r.getK()[y * w + x] == 0.5) ++white;
            }
        }
        const double share = double(white) / total;
        QVERIFY2(std::abs(share - 0.25) < 0.02, qPrintable(QString("share = %1").arg(share)));
    }

    void sameSeedGivesSameLayout()
    {
        SimulationRunner a(40, 40), b(40, 40), c(40, 40);
        a.setSeed(99); b.setSeed(99); c.setSeed(100);
        a.generateRandomValues(0.4);
        b.generateRandomValues(0.4);
        c.generateRandomValues(0.4);
        QCOMPARE(a.getK(), b.getK());
        QVERIFY(a.getK() != c.getK());
    }

    // ---------- threaded run ----------

    void runEmitsFramesThenFinished()
    {
        const int w = 12, h = 12;
        ThreadedRunner tr(w, h, /*steps*/ 50, /*frameEvery*/ 10);
        tr.start();

        QVERIFY(tr.finished->wait(5000));
        QTRY_COMPARE(tr.frames->count(), 5);       // steps 0, 10, 20, 30, 40
        for (int i = 0; i < 5; ++i) {
            QCOMPARE(frameStep(*tr.frames, i), i * 10);
            QCOMPARE(tr.frames->at(i).at(1).value<std::vector<double>>().size(), size_t(w * h));
        }
    }

    void knownMaxTSkipsEvaluation()
    {
        ThreadedRunner tr(12, 12, 10, 5);
        tr.start();

        QVERIFY(tr.initial->wait(1000));
        QCOMPARE(tr.initial->count(), 1);
        QCOMPARE(tr.initial->at(0).at(0).toDouble(), 42.0);
        QVERIFY(tr.finished->wait(5000));
    }

    void stopEndsRunEarly()
    {
        const int steps = 50'000'000;   // would take far too long without stopping
        ThreadedRunner tr(12, 12, steps, /*frameEvery*/ 1000);
        tr.start();

        QVERIFY(tr.frames->wait(5000));
        QElapsedTimer timer;
        timer.start();
        tr.runner->stop();

        QVERIFY2(tr.finished->wait(1000), "finished not emitted within 1 s after stop()");
        QVERIFY(timer.elapsed() < 1000);
        QVERIFY(tr.thread.wait(1000));
        QVERIFY(frameStep(*tr.frames, tr.frames->count() - 1) < steps - 1);
    }

    void frameEveryCanChangeDuringRun()
    {
        ThreadedRunner tr(12, 12, 50'000'000, /*frameEvery*/ 1000,
                          std::chrono::milliseconds(1));   // bound the frame rate
        tr.start();

        QVERIFY(tr.frames->wait(5000));
        tr.runner->setFrameEvery(1);

        QTRY_VERIFY_WITH_TIMEOUT(tr.frames->count() >= 30, 5000);
        tr.runner->stop();
        QVERIFY(tr.finished->wait(2000));

        const int n = tr.frames->count();
        QCOMPARE(frameStep(*tr.frames, n - 1) - frameStep(*tr.frames, n - 2), 1);
    }
};

QTEST_MAIN(TstSimulationRunner)
#include "tst_simulationrunner.moc"
