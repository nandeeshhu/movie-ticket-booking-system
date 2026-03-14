#include "utils/Logger.h"
#include <iomanip>
#include <sstream>

Logger* Logger::instance = nullptr;
std::mutex Logger::instanceMutex;

Logger::Logger() : minLevel(LogLevel::INFO), consoleOutput(true) {
    // Open log file with timestamp in name
    auto now = std::chrono::system_clock::now();
    auto time = std::chrono::system_clock::to_time_t(now);
    
    std::ostringstream oss;
    oss << "logs/booking_system_"
        << std::put_time(std::localtime(&time), "%Y%m%d_%H%M%S")
        << ".log";
    
    // Create logs directory if it doesn't exist
    system("mkdir -p logs");
    
    logFile.open(oss.str(), std::ios::out | std::ios::app);
    if (!logFile.is_open()) {
        std::cerr << "Failed to open log file: " << oss.str() << std::endl;
    }
}

Logger::~Logger() {
    if (logFile.is_open()) {
        logFile.close();
    }
}

Logger* Logger::getInstance() {
    std::lock_guard<std::mutex> lock(instanceMutex);
    if (instance == nullptr) {
        instance = new Logger();
    }
    return instance;
}

std::string Logger::getCurrentTime() {
    auto now = std::chrono::system_clock::now();
    auto time = std::chrono::system_clock::to_time_t(now);
    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
        now.time_since_epoch()) % 1000;
    
    std::ostringstream oss;
    oss << std::put_time(std::localtime(&time), "%Y-%m-%d %H:%M:%S")
        << "." << std::setfill('0') << std::setw(3) << ms.count();
    return oss.str();
}

std::string Logger::levelToString(LogLevel level) {
    switch(level) {
        case LogLevel::DEBUG: return "DEBUG";
        case LogLevel::INFO: return "INFO";
        case LogLevel::WARNING: return "WARNING";
        case LogLevel::ERROR: return "ERROR";
        default: return "UNKNOWN";
    }
}

void Logger::setMinLevel(LogLevel level) {
    minLevel = level;
}

void Logger::enableConsoleOutput(bool enable) {
    consoleOutput = enable;
}

void Logger::log(LogLevel level, const std::string& message) {
    if (level < minLevel) return;
    
    std::lock_guard<std::mutex> lock(writeMutex);
    
    std::string logMessage = "[" + getCurrentTime() + "] "
                            + "[" + levelToString(level) + "] "
                            + message;
    
    if (logFile.is_open()) {
        logFile << logMessage << std::endl;
        logFile.flush();
    }
    
    if (consoleOutput) {
        if (level == LogLevel::ERROR) {
            std::cerr << logMessage << std::endl;
        } else {
            std::cout << logMessage << std::endl;
        }
    }
}

void Logger::debug(const std::string& message) {
    log(LogLevel::DEBUG, message);
}

void Logger::info(const std::string& message) {
    log(LogLevel::INFO, message);
}

void Logger::warning(const std::string& message) {
    log(LogLevel::WARNING, message);
}

void Logger::error(const std::string& message) {
    log(LogLevel::ERROR, message);
}

void Logger::logBooking(const std::string& bookingId, const std::string& action) {
    log(LogLevel::INFO, "Booking [" + bookingId + "] - " + action);
}

void Logger::logSeatLock(const std::string& seatId, const std::string& userId) {
    log(LogLevel::DEBUG, "Seat lock - Seat: " + seatId + " User: " + userId);
}