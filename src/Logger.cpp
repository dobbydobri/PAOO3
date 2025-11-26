#include "Logger.hpp"
#include <iostream>
#include <chrono>
#include <iomanip>
#include <sstream>

Logger::Logger(const std::string& filename) : logFileName(filename) {
    logFile.open(filename, std::ios::app);
    if (logFile.is_open()) {
        std::cout << "[Logger] Created logger for: " << filename << std::endl;
        log("Logger initialized");
    } else {
        std::cerr << "[Logger] Failed to open: " << filename << std::endl;
    }
}

Logger::~Logger() {
    if (logFile.is_open()) {
        log("Logger shutting down");
        logFile.close();
        std::cout << "[Logger] Destroyed logger for: " << logFileName << std::endl;
    }
}

Logger::Logger(Logger&& other) noexcept 
    : logFileName(std::move(other.logFileName)),
      logFile(std::move(other.logFile)) {
    std::cout << "[Logger] Move constructor: ownership transferred" << std::endl;
}

Logger& Logger::operator=(Logger&& other) noexcept {
    if (this != &other) {
        if (logFile.is_open()) {
            logFile.close();
        }
        logFileName = std::move(other.logFileName);
        logFile = std::move(other.logFile);
        std::cout << "[Logger] Move assignment: ownership transferred" << std::endl;
    }
    return *this;
}

void Logger::log(const std::string& message) {
    if (!logFile.is_open()) return;
    
    auto now = std::chrono::system_clock::now();
    auto time = std::chrono::system_clock::to_time_t(now);
    
    std::stringstream ss;
    ss << std::put_time(std::localtime(&time), "%Y-%m-%d %H:%M:%S");
    
    logFile << "[" << ss.str() << "] " << message << std::endl;
    logFile.flush();
}

bool Logger::isOpen() const {
    return logFile.is_open();
}

std::unique_ptr<Logger> createLogger(const std::string& filename) {
    std::cout << "[Factory] Creating unique_ptr<Logger>" << std::endl;
    return std::make_unique<Logger>(filename);
}