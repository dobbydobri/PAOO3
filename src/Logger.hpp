#ifndef LOGGER_HPP
#define LOGGER_HPP

#include <string>
#include <fstream>
#include <mutex>
#include <memory>

/**
 * Logger - Real-life example for unique_ptr
 * 
 * Use case: Application logging system
 * - Only ONE logger instance should write to a log file
 * - Multiple loggers writing to same file = data corruption
 * - Must have EXCLUSIVE ownership of file handle
 * 
 * Why unique_ptr?
 * - Logger owns file handle exclusively
 * - Cannot copy logger (would duplicate file access)
 * - Can transfer ownership (move log to different subsystem)
 */
class Logger {
private:
    std::string logFileName;
    std::ofstream logFile;
    
public:
    explicit Logger(const std::string& filename);
    ~Logger();
    
    // Delete copy operations - only one logger per file
    Logger(const Logger&) = delete;
    Logger& operator=(const Logger&) = delete;
    
    // Allow move - transfer ownership
    Logger(Logger&& other) noexcept;
    Logger& operator=(Logger&& other) noexcept;
    
    void log(const std::string& message);
    bool isOpen() const;
};

// Factory function - returns unique_ptr to show exclusive ownership
std::unique_ptr<Logger> createLogger(const std::string& filename);

#endif // LOGGER_HPP