#pragma once

#define _CRT_SECURE_NO_DEPRECATE

// Sync logger (single-thread) for graphics engine. C++ 20
#include "Core/DogEnginePCH.h"

#include <functional>
#include <cstdio>
#include <deque>
#include <format>
#include <map>
#include <memory>
#include <source_location>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <vector>

/**
 * @brief Severity levels for the logging system.
 */
enum class LogLevel { Trace, Info, Warn, Error, Fatal };

/**
 * @brief Converts a log level to its readable string representation.
 * @param level Severity level to convert.
 * @return Constant string representing the level (e.g. "TRACE", "INFO ").
 */
const DOGchar* ToString(LogLevel level);

/**
 * @brief Structure that encapsulates all data associated with an individual log entry.
 */
struct LogRecord {
    LogLevel level;                 ///< Message severity level.
    std::string_view category;      ///< Origin category or subsystem (e.g. "Render", "Core").
    std::string_view message;       ///< Formatted log message.
    std::source_location where;     ///< Location in the source code where the log was emitted.
};

// ---------- Sinks: interchange destiny ----------

/**
 * @brief Abstract base class for log output destinations (console, file, buffer, etc.).
 */
class LogSink {
public:
    virtual ~LogSink() = default;

    /**
     * @brief Writes a log record to the corresponding destination.
     * @param rec Structure containing the log information to emit.
     */
    virtual DOGvoid Write(const LogRecord& rec) = 0;

    /**
     * @brief Flushes any pending write buffer to the destination.
     */
    virtual DOGvoid Flush() {}
};

/**
 * @brief Sink that emits logs to standard error (stderr) using ANSI color codes.
 */
class ConsoleSink : public LogSink {
public:
    /**
     * @brief Writes the record to stderr, colored according to its severity.
     * @param rec Log record to write.
     */
    DOGvoid Write(const LogRecord& rec) override;

    /**
     * @brief Forces the stderr buffer to flush.
     */
    DOGvoid Flush() override { std::fflush(stderr); }
};

/**
 * @brief Sink that writes logs directly to a text file on disk.
 */
class FileSink : public LogSink {
public:
    /**
     * @brief Opens or creates the specified file in append mode.
     * @param path Path to the file where logs will be stored.
     */
    explicit FileSink(const DOGchar* path);

    /**
     * @brief Destructor. Closes the file descriptor if it was open.
     */
    ~FileSink() override;

    /**
     * @brief Writes the formatted record to the log file.
     * @param rec Log record to write.
     */
    DOGvoid Write(const LogRecord& rec) override;

    /**
     * @brief Forces the file buffer to flush to disk.
     */
    DOGvoid Flush() override { if (file_) std::fflush(file_); }
private:
    std::FILE* file_ = nullptr;
};

/**
 * @brief Stores the last N lines in memory (useful for an overlay or in-engine console).
 */
class RingBufferSink : public LogSink {
public:
    /**
     * @brief Initializes the ring buffer with a maximum line capacity.
     * @param capacity Maximum number of lines to retain in memory.
     */
    explicit RingBufferSink(DOGsize capacity = 256) : capacity_(capacity) {}

    /**
     * @brief Adds a new record to the buffer. If it exceeds capacity, discards the oldest one.
     * @param rec Log record to store.
     */
    DOGvoid Write(const LogRecord& rec) override;

    /**
     * @brief Gets the lines currently stored in the ring buffer.
     * @return Constant reference to the queue of log lines.
     */
    const std::deque<std::string>& Lines() const { return lines_; }
private:
    DOGsize capacity_;
    std::deque<std::string> lines_;
};

/**
 * @brief Helper structure for capturing the format string and caller location
 *        (source_location) at compile time.
 */
template <class... Args>
struct FmtLoc {
    std::format_string<Args...> fmt;
    std::source_location loc;

    /**
     * @brief Consteval constructor that deduces the format string and captures the current location.
     * @param s Format string compatible with std::format.
     * @param l Source code location (the current call by default).
     */
    template <class T>
    consteval FmtLoc(const T& s, std::source_location l = std::source_location::current())
        : fmt(s), loc(l) {}
};
template <class... Args>
using FmtLocFor = FmtLoc<std::type_identity_t<Args>...>;

// ---------- DogLogger: normal instance, injectable ----------

/**
 * @brief Main class for the logging system. Manages sinks and level and category filters.
 */
class DogLogger {
public:
    /**
     * @brief Constructs a DogLogger instance with a global minimum severity level.
     * @param minLevel Minimum level required to emit a log (Trace by default).
     */
    explicit DogLogger(LogLevel minLevel = LogLevel::Trace) : minLevel_(minLevel) {}

    /**
     * @brief Destructor. Flushes all sinks before destruction.
     */
    ~DogLogger() { Flush(); }

    DogLogger(const DogLogger&) = delete;
    //DogLogger& operator=(const DogLogger&) = delete;

    /**
     * @brief Registers a new output destination (sink) with the logger.
     * @param sink Unique pointer owning the sink to add.
     */
    DOGvoid AddSink(std::unique_ptr<LogSink> sink) { sinks_.push_back(std::move(sink)); }

    /**
     * @brief Configures the global minimum severity level.
     * @param level New global minimum level.
     */
    DOGvoid SetLevel(LogLevel level) { minLevel_ = level; }

    /**
     * @brief Configures a category-specific minimum severity level.
     * @param category Category name (e.g. "Render", "Physics").
     * @param level Minimum level assigned to that category.
     */
    DOGvoid SetCategoryLevel(const std::string& category, LogLevel level) { categoryLevels_[category] = level; }

    /**
     * @brief Checks whether a message with the specified level and category should be processed.
     * @param level Severity level to evaluate.
     * @param category Message category.
     * @return true if the level is greater than or equal to the category-specific or global minimum; false otherwise.
     */
    DOG_API DOGbool Enabled(LogLevel level, std::string_view category) const;

    /**
     * @brief Writes a log message directly by sending it to all registered sinks.
     * @param level Message severity level.
     * @param category Message category.
     * @param message Already formatted message text.
     * @param where Location in the source code where the log originated.
     */
    DOG_API DOGvoid Write(LogLevel level, std::string_view category, std::string_view message,
               std::source_location where = std::source_location::current());

    /**
     * @brief Flushes the buffers of all registered sinks.
     */
    DOGvoid Flush();

    /**
     * @brief Formats and emits a message if the level and category are enabled.
     * @tparam Args Types of the arguments to format.
     * @param level Message severity level.
     * @param category Log category or subsystem.
     * @param f FmtLoc structure containing the format string and caller location.
     * @param args Arguments to substitute into the format string.
     */
    template <class... Args>
    DOGvoid Log(LogLevel level, std::string_view category, FmtLocFor<Args...> f, Args&&... args) {
         if (!Enabled(level, category)) return;               // do not format filtered messages
        Write(level, category, std::format(f.fmt, std::forward<Args>(args)...), f.loc);
    }

private:
    LogLevel minLevel_;
    std::map<std::string, LogLevel, std::less<>> categoryLevels_;
    std::vector<std::unique_ptr<LogSink>> sinks_;
};

// ---------- Channel: DogLogger + fixed category (injected into subsystems) ----------

/**
 * @brief Encapsulates a DogLogger and a fixed category to simplify logging in specific subsystems.
 */
class LogChannel {
public:
    /**
     * @brief Creates a channel associated with a DogLogger instance and a default category.
     * @param logger Reference to the DogLogger to use.
     * @param category Category name identifying all messages from the channel.
     */
    LogChannel(DogLogger& logger, std::string category) : logger_(&logger), category_(std::move(category)) {}

    /**
     * @brief Logs a Trace-level message in the channel's category.
     * @param f Format string and location.
     * @param a Arguments for formatting.
     */
    template <class... A> DOGvoid Trace(FmtLocFor<A...> f, A&&... a) { logger_->Log(LogLevel::Trace, category_, f, std::forward<A>(a)...); }

    /**
     * @brief Logs an Info-level message in the channel's category.
     * @param f Format string and location.
     * @param a Arguments for formatting.
     */
    template <class... A> DOGvoid Info (FmtLocFor<A...> f, A&&... a) { logger_->Log(LogLevel::Info,  category_, f, std::forward<A>(a)...); }

    /**
     * @brief Logs a Warn-level message in the channel's category.
     * @param f Format string and location.
     * @param a Arguments for formatting.
     */
    template <class... A> DOGvoid Warn (FmtLocFor<A...> f, A&&... a) { logger_->Log(LogLevel::Warn,  category_, f, std::forward<A>(a)...); }

    /**
     * @brief Logs an Error-level message in the channel's category.
     * @param f Format string and location.
     * @param a Arguments for formatting.
     */
    template <class... A> DOGvoid Error(FmtLocFor<A...> f, A&&... a) { logger_->Log(LogLevel::Error, category_, f, std::forward<A>(a)...); }

private:
    DogLogger* logger_;
    std::string category_;
};

// ---------- Optional global access (service locator with null object) ----------
namespace Log {
    /**
     * @brief Sets the global logger instance (the engine calls this at startup; nullptr at shutdown).
     * @param logger Pointer to the logger instance to register globally.
     */
    DOGvoid SetGlobal(DogLogger* logger);

    /**
     * @brief Provides access to the global logger instance (never returns null).
     * @return Reference to the active global DogLogger instance or a default null instance.
     */
    DOG_API DogLogger& Get();
}

// Macros for standalone code: capture file/line and do not format filtered messages.
#define LOG_IMPL(level, cat, ...)                                                        \
    do {                                                                                 \
        if (Log::Get().Enabled(level, cat))                                              \
            Log::Get().Write(level, cat, std::format(__VA_ARGS__),                       \
                             std::source_location::current());                           \
    } while (0)

#ifdef NDEBUG
    #define LOG_TRACE(cat, ...) ((DOGvoid)0)
#else
    #define LOG_TRACE(cat, ...) LOG_IMPL(LogLevel::Trace, cat, __VA_ARGS__)
#endif
#define LOG_INFO(cat, ...)  LOG_IMPL(LogLevel::Info,  cat, __VA_ARGS__)
#define LOG_WARN(cat, ...)  LOG_IMPL(LogLevel::Warn,  cat, __VA_ARGS__)
#define LOG_ERROR(cat, ...) LOG_IMPL(LogLevel::Error, cat, __VA_ARGS__)
#define LOG_FATAL(cat, ...) LOG_IMPL(LogLevel::Fatal, cat, __VA_ARGS__)
