#include "utils/TimeUtils.h"
#include <sstream>
#include <iomanip>
#include <ctime>

std::chrono::system_clock::time_point TimeUtils::now() {
    return std::chrono::system_clock::now();
}

std::string TimeUtils::toString(const std::chrono::system_clock::time_point& tp) {
    auto time = std::chrono::system_clock::to_time_t(tp);
    std::stringstream ss;
    ss << std::put_time(std::localtime(&time), "%Y-%m-%d %H:%M");
    return ss.str();
}

std::chrono::system_clock::time_point TimeUtils::fromString(const std::string& timeStr) {
    std::tm tm = {};
    std::stringstream ss(timeStr);
    ss >> std::get_time(&tm, "%Y-%m-%d %H:%M");
    return std::chrono::system_clock::from_time_t(std::mktime(&tm));
}

bool TimeUtils::isPast(const std::chrono::system_clock::time_point& tp) {
    return tp < now();
}

long TimeUtils::minutesUntil(const std::chrono::system_clock::time_point& tp) {
    auto diff = tp - now();
    return std::chrono::duration_cast<std::chrono::minutes>(diff).count();
}

std::vector<std::chrono::system_clock::time_point> 
TimeUtils::generateShowTimings(int days, int startHour, int intervalMinutes) {
    std::vector<std::chrono::system_clock::time_point> timings;
    
    auto currentTime = now();
    time_t tt = std::chrono::system_clock::to_time_t(currentTime);
    tm local_tm = *localtime(&tt);
    
    // Start from tomorrow
    local_tm.tm_mday += 1;
    local_tm.tm_hour = startHour;
    local_tm.tm_min = 0;
    local_tm.tm_sec = 0;
    
    for (int day = 0; day < days; day++) {
        for (int slot = 0; slot < 24 * 60 / intervalMinutes; slot++) {
            auto tp = std::chrono::system_clock::from_time_t(std::mktime(&local_tm));
            timings.push_back(tp);
            
            // Add interval minutes
            local_tm.tm_min += intervalMinutes;
            if (local_tm.tm_min >= 60) {
                local_tm.tm_hour += local_tm.tm_min / 60;
                local_tm.tm_min %= 60;
            }
        }
        local_tm.tm_mday += 1;
        local_tm.tm_hour = startHour;
        local_tm.tm_min = 0;
    }
    
    return timings;
}

bool TimeUtils::overlaps(const std::chrono::system_clock::time_point& start1,
                         const std::chrono::system_clock::time_point& end1,
                         const std::chrono::system_clock::time_point& start2,
                         const std::chrono::system_clock::time_point& end2) {
    return !(end1 <= start2 || end2 <= start1);
}