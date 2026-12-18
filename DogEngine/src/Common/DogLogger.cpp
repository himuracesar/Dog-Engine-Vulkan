#include <Core/DogEnginePCH.h>

#include "Common/DogLogger.h"

#include <chrono>
#include <cstring>

/**
 * @brief Converts a LogLevel value to a fixed-width string (5 characters wide).
 * @param level Severity level to convert.
 * @return Constant string representing the level ("TRACE", "INFO ", "WARN ", "ERROR", "FATAL", or "?????").
 */
const DOGchar* ToString(LogLevel level) {
    switch (level) {
        case LogLevel::Trace: return "TRACE";
        case LogLevel::Info:  return "INFO ";
        case LogLevel::Warn:  return "WARN ";
        case LogLevel::Error: return "ERROR";
        case LogLevel::Fatal: return "FATAL";
    }
    return "?????";
}

/**
 * @brief Extracts the file name by removing preceding directory paths ('/' or '\\').
 * @param path Full file path provided by source_location.
 * @return Pointer to the beginning of the file name within the original path.
 */
static const DOGchar* FileName(const DOGchar* path) {
    const DOGchar* s1 = std::strrchr(path, '/');
    const DOGchar* s2 = std::strrchr(path, '\\');
    const DOGchar* s = s1 > s2 ? s1 : s2;
    return s ? s + 1 : path;
}

/**
 * @brief Formats a complete log entry in a human-readable form.
 * Resulting format: [Dog Engine <ms>] [<LEVEL>] [<CATEGORY>] <MESSAGE> (<FILE>:<LINE>)
 * @param r LogRecord structure containing the entry data.
 * @return Formatted string ready to be sent to the sinks.
 */
static std::string Format(const LogRecord& r) {
    using namespace std::chrono;
    auto ms = duration_cast<milliseconds>(steady_clock::now().time_since_epoch()).count() % 1000000;

    time_t t = time(0);   // get time now
    struct tm* now = localtime(&t);

    return std::format("[Dog Engine {:>7}ms -> {:02d}/{:02d}/{:04d} {:02d}:{:02d}:{:02d}] [{}] [{}] {} ({}:{})", ms, 
        now->tm_mday, now->tm_mon + 1, now->tm_year + 1900, now->tm_hour, now->tm_min, now->tm_sec,
        ToString(r.level), r.category, r.message, FileName(r.where.file_name()), r.where.line());
}

// ---- Sinks ----

/**
 * @brief Writes a log record to standard error (stderr), applying ANSI escape codes
 *        to color the text according to its severity.
 * @param rec Log record to write.
 */
DOGvoid ConsoleSink::Write(const LogRecord& rec) {
    const DOGchar* color = "\033[0m";
    switch (rec.level) {
        case LogLevel::Trace: color = "\033[90m"; break;
        case LogLevel::Warn:  color = "\033[33m"; break;
        case LogLevel::Error:
        case LogLevel::Fatal: color = "\033[31m"; break;
        default: break;
    }
    std::fprintf(stderr, "%s%s\033[0m\n", color, Format(rec).c_str());
}

/**
 * @brief FileSink constructor. Opens the log file in append mode ("a+").
 * @param path Path to the log file.
 */
FileSink::FileSink(const DOGchar* path) { file_ = std::fopen(path, "a+"); }

/**
 * @brief FileSink destructor. Closes the file descriptor if it remains open.
 */
FileSink::~FileSink() { if (file_) std::fclose(file_); }

/**
 * @brief Writes the formatted record to the open text file.
 * @param rec Log record to persist.
 */
DOGvoid FileSink::Write(const LogRecord& rec) {
    if (file_) std::fprintf(file_, "%s\n", Format(rec).c_str());
}

/**
 * @brief Writes a record to the in-memory ring buffer. If the buffer reaches its maximum capacity,
 *        it removes the oldest entry before inserting the new one.
 * @param rec Log record to store.
 */
DOGvoid RingBufferSink::Write(const LogRecord& rec) {
    if (lines_.size() >= capacity_) lines_.pop_front();
    lines_.push_back(Format(rec));
}

// ---- DogLogger ----

/**
 * @brief Determines whether a message with a specific level and category should be logged according to the active filters.
 *        If a rule exists for the specified category, its level is used; otherwise, the global minimum level is used.
 * @param level Message level to evaluate.
 * @param category Message category.
 * @return true if the level meets or exceeds the configured minimum threshold; false otherwise.
 */
DOGbool DogLogger::Enabled(LogLevel level, std::string_view category) const {
    auto it = categoryLevels_.find(category);
    LogLevel min = (it != categoryLevels_.end()) ? it->second : minLevel_;
    return level >= min;
}

/**
 * @brief Sends the log record to all registered sinks and forces an immediate flush
 *        if the level is Error or Fatal to prevent information loss in the event of a critical failure.
 * @param level Severity level.
 * @param category Message category or subsystem.
 * @param message Message to log.
 * @param where Location of the call site.
 */
DOGvoid DogLogger::Write(LogLevel level, std::string_view category, std::string_view message,
                   std::source_location where) {
    LogRecord rec{level, category, message, where};
    for (auto& s : sinks_) s->Write(rec);
    if (level >= LogLevel::Error) Flush();   // lo importante nunca se pierde en un crash
}

/**
 * @brief Requests each registered sink to flush its internal buffers to its respective destination.
 */
DOGvoid DogLogger::Flush() {
    for (auto& s : sinks_) s->Flush();
}

// ---- Global ----
namespace {
    DogLogger* g_logger = nullptr;
}

namespace Log {
    /**
 * @brief Sets the global DogLogger instance (Service Locator).
 * @param logger Pointer to the active logger instance, or nullptr when shutting down the engine.
     */
    DOGvoid SetGlobal(DogLogger* logger) { g_logger = logger; }

    /**
 * @brief Provides access to the global DogLogger instance.
 *        If no instance has been configured (or after shutdown), it returns a static "null"
 *        instance configured at the Fatal level with no sinks, aDOGvoiding exceptions from dereferencing a null pointer.
 * @return Reference to the global DogLogger instance.
     */
    DogLogger& Get() {
        if (g_logger) return *g_logger;
        static DogLogger* null = new DogLogger(LogLevel::Fatal);   // no sinks; intentionally leaked
        return *null;
    }
}
