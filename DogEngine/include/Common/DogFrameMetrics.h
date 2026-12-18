#pragma once
#ifndef DOG_FRAME_METRICS_H
#define DOG_FRAME_METRCS_H

#include <Core/DogEnginePCH.h>

#include <SDL3/SDL.h>
#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace Dog {
    /**
     * @brief Holds per-frame timing values and cached average performance metrics.
     */
    struct FrameStep {
        DOGfloat rawDt = 0.0f;  ///< Actual frame duration in seconds (for UI, non-physics animations, or camera).
        DOGfloat simDt = 0.0f;  ///< Frame duration clamped to maxSimDt (for physics, AI, or fixed-timestep accumulator).
        DOGdouble avgMs = 0.0;  ///< Arithmetic mean of the last count frame samples in milliseconds.
        DOGdouble avgFps = 0.0; ///< Equivalent FPS for the average frame time (1000.0 / avgMs).
    };

    /**
     * @brief Ring-buffer collector that tracks frame times and computes average, 1% low, and 0.1% low metrics.
     * @tparam Capacity Maximum number of frame time samples stored in the buffer (must be >= 1024).
     */
    template<DOGsize Capacity = 2048>
    struct FrameMetrics {
        static_assert(Capacity >= 1024, "Use >= 1024 samples so 0.1% lows are meaningful");

        std::array<DOGdouble, Capacity> samplesMs{};
        std::array<DOGdouble, Capacity> scratchMs{};

        DOGsize writeIndex = 0;
        DOGsize count = 0;

        DOGdouble lastFrameMs = 0.0;
        DOGdouble avgMs = 0.0;            ///< Arithmetic mean of the last count samples in milliseconds.
        DOGdouble avgFps = 0.0;           ///< Equivalent FPS for the average frame time (1000.0 / avgMs).

        DOGdouble p99Ms = 0.0;            ///< 99th percentile frame time in milliseconds (slowest 1% of frames).
        DOGdouble onePctLowFps = 0.0;

        DOGdouble p999Ms = 0.0;           ///< 99.9th percentile frame time in milliseconds (slowest 0.1% of frames).
        DOGdouble pointOnePctLowFps = 0.0;

        /**
         * @brief Initializes the frame metrics collector by resetting all counters and statistics.
         */
        DOGvoid Init() {
            Reset();
        }

        /**
         * @brief Resets the sample buffer indices and clears all computed frame time metrics.
         */
        DOGvoid Reset() {
            writeIndex = 0;
            count = 0;
            lastFrameMs = 0.0;
            avgMs = 0.0;
            avgFps = 0.0;
            p99Ms = 0.0;
            onePctLowFps = 0.0;
            p999Ms = 0.0;
            pointOnePctLowFps = 0.0;
        }

        /**
         * @brief Converts a performance counter delta to milliseconds and records it as a frame sample.
         * @param deltaTicks Elapsed ticks between the previous and current frame.
         * @param frequency Performance counter frequency in ticks per second.
         */
        DOGvoid PushDeltaTicks(DOGuint64 deltaTicks, DOGuint64 frequency) {
            if (frequency == 0) return;

            const DOGdouble ms = (static_cast<DOGdouble>(deltaTicks) * 1000.0) /
                static_cast<DOGdouble>(frequency);
            PushFrameMs(ms);
        }

        /**
         * @brief Stores a positive frame duration in milliseconds inside the circular sample buffer.
         * @param ms Frame duration in milliseconds. Values less than or equal to 0 are ignored.
         */
        DOGvoid PushFrameMs(DOGdouble ms) {
            if (ms <= 0.0) return;

            lastFrameMs = ms;
            samplesMs[writeIndex] = ms;
            writeIndex = (writeIndex + 1) % Capacity;
            if (count < Capacity) {
                ++count;
            }
        }

        /**
         * @brief Recomputes average frame time/FPS and the 1% and 0.1% low percentiles from buffered samples.
         * Call periodically (e.g., every 250-500 ms) rather than on every tick.
         */
        DOGvoid Recalculate() {
            if (count == 0) return;

            DOGdouble sumMs = 0.0;
            for (DOGsize i = 0; i < count; ++i) {
                const DOGdouble v = samplesMs[i];
                scratchMs[i] = v;
                sumMs += v;
            }

            avgMs = sumMs / static_cast<DOGdouble>(count);
            avgFps = (avgMs > 0.0) ? (1000.0 / avgMs) : 0.0;

            std::sort(scratchMs.begin(), scratchMs.begin() + static_cast<ptrdiff_t>(count));

            // 1% lows -> 99th percentile in ms
            const DOGsize idx99 = std::min((count * 99) / 100, count - 1);
            p99Ms = scratchMs[idx99];
            onePctLowFps = (p99Ms > 0.0) ? (1000.0 / p99Ms) : 0.0;

            // 0.1% lows -> 99.9th percentile in ms
            const DOGsize idx999 = std::min((count * 999) / 1000, count - 1);
            p999Ms = scratchMs[idx999];
            pointOnePctLowFps = (p999Ms > 0.0) ? (1000.0 / p999Ms) : 0.0;
        }
    };
}

#endif
