#ifndef LOGGER_H
#define LOGGER_H

#include <string>
#include <fstream>
#include <mutex>
#include <chrono>
#include <iostream>

enum class LogLevel {
    DEBUG,
    INFO,
    WARNING,
    ERROR
};

class Logger {
private:
    static Logger* instance;
    static std::mutex instanceMutex;
    
    std::ofstream logFile;
    LogLevel minLevel;
    std::mutex writeMutex;
    bool consoleOutput;
    
    Logger();
    ~Logger();
    
    std::string getCurrentTime();
    std::string levelToString(LogLevel level);

public:
    static Logger* getInstance();
    
    void setMinLevel(LogLevel level);
    void enableConsoleOutput(bool enable);
    
    void log(LogLevel level, const std::string& message);
    void debug(const std::string& message);
    void info(const std::string& message);
    void warning(const std::string& message);
    void error(const std::string& message);
    
    // For tracking booking operations
    void logBooking(const std::string& bookingId, const std::string& action);
    void logSeatLock(const std::string& seatId, const std::string& userId);
};

#endif