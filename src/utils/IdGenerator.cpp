#include "utils/IdGenerator.h"
#include <sstream>
#include <iomanip>
#include <chrono>

IdGenerator* IdGenerator::instance = nullptr;
std::mutex IdGenerator::instanceMutex;

IdGenerator* IdGenerator::getInstance() {
    std::lock_guard<std::mutex> lock(instanceMutex);
    if (instance == nullptr) {
        instance = new IdGenerator();
    }
    return instance;
}

std::string IdGenerator::generateBookingId() {
    auto now = std::chrono::system_clock::now();
    auto time = std::chrono::system_clock::to_time_t(now);
    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
        now.time_since_epoch()) % 1000;
    
    std::ostringstream oss;
    oss << "BKG" << std::put_time(std::localtime(&time), "%Y%m%d%H%M%S")
        << std::setfill('0') << std::setw(3) << ms.count()
        << bookingCounter++;
    return oss.str();
}

std::string IdGenerator::generateUserId() {
    std::ostringstream oss;
    oss << "USR" << std::to_string(userCounter++);
    return oss.str();
}

std::string IdGenerator::generateShowId() {
    std::ostringstream oss;
    oss << "SHW" << std::to_string(showCounter++);
    return oss.str();
}

std::string IdGenerator::generatePaymentId() {
    auto now = std::chrono::system_clock::now();
    auto time = std::chrono::system_clock::to_time_t(now);
    
    std::ostringstream oss;
    oss << "PAY" << std::put_time(std::localtime(&time), "%Y%m%d%H%M%S")
        << std::to_string(rand() % 1000);
    return oss.str();
}

std::string IdGenerator::generateId(const std::string& prefix) {
    auto now = std::chrono::system_clock::now();
    auto time = std::chrono::system_clock::to_time_t(now);
    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
        now.time_since_epoch()) % 1000;
    
    std::ostringstream oss;
    oss << prefix << std::put_time(std::localtime(&time), "%Y%m%d%H%M%S")
        << std::setfill('0') << std::setw(3) << ms.count()
        << std::to_string(rand() % 1000);
    return oss.str();
}