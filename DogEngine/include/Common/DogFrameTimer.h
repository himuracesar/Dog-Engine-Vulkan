#pragma once
#ifndef DOG_FRAME_TIMER_H
#define DOG_FRAME_TIMER_H

#include <Core/DogEnginePCH.h>

#include "Common/DogFrameMetrics.h"

/**
 * @brief Measures frame durations using SDL3 high-resolution performance counters and updates frame metrics.
 */
class DogFrameTimer {
public:
    Dog::FrameMetrics<2048> metrics;

    /**
     * @brief Initializes the timer frequency, counter baseline, and underlying metrics collector.
     */
    DOGvoid Init();

    /**
     * @brief Advances the timer by one frame, records the sample, and periodically recalculates metrics.
     * @param maxSimDt Upper bound in seconds for the clamped simulation delta time (default 0.05s).
     * @return FrameStep containing raw delta time, clamped simulation delta time, and cached averages.
     */
    Dog::FrameStep Tick(DOGfloat maxSimDt = 0.05f);

private:
    DOGuint64 frequency = 0;
    DOGuint64 prevCounter = 0;
    DOGuint64 lastReportCounter = 0;
};

#endif
