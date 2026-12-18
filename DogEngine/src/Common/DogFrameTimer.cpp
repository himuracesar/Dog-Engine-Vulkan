#include <Core/DogEnginePCH.h>
#include "Common/DogFrameTimer.h"

/**
 * @brief Initializes the timer frequency, counter baseline, and underlying metrics collector.
 */
DOGvoid DogFrameTimer::Init() {
    frequency = SDL_GetPerformanceFrequency();
    prevCounter = SDL_GetPerformanceCounter();
    lastReportCounter = prevCounter;
    metrics.Init();
}

/**
 * @brief Advances the timer by one frame, records the sample, and recalculates metrics every 250 ms.
 * @param maxSimDt Upper bound in seconds for the clamped simulation delta time.
 * @return FrameStep containing raw delta time, clamped simulation delta time, and cached averages.
 */
Dog::FrameStep DogFrameTimer::Tick(DOGfloat maxSimDt) {
    const DOGuint64 now = SDL_GetPerformanceCounter();
    const DOGuint64 deltaTicks = now - prevCounter;
    prevCounter = now;

    metrics.PushDeltaTicks(deltaTicks, frequency);

    const DOGdouble elapsedMs = ((now - lastReportCounter) * 1000.0) /
        static_cast<DOGdouble>(frequency);
    if (elapsedMs >= 250.0) {
        metrics.Recalculate();
        lastReportCounter = now;
    }

    const DOGdouble rawSeconds = static_cast<DOGdouble>(deltaTicks) /
        static_cast<DOGdouble>(frequency);
    const DOGfloat rawDt = static_cast<DOGfloat>(rawSeconds);
    const DOGfloat simDt = static_cast<DOGfloat>(
        std::min(rawSeconds, static_cast<DOGdouble>(maxSimDt)));

    return Dog::FrameStep{ rawDt, simDt, metrics.avgMs, metrics.avgFps };
}
