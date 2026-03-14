#ifndef TIME_UTILS_H
#define TIME_UTILS_H

#include <chrono>
#include <string>
#include <vector>

class TimeUtils {
public:
    // Get current time
    static std::chrono::system_clock::time_point now();
    
    // Format time to string
    static std::string toString(const std::chrono::system_clock::time_point& tp);
    
    // Parse time from string
    static std::chrono::system_clock::time_point fromString(const std::string& timeStr);
    
    // Check if time is in the past
    static bool isPast(const std::chrono::system_clock::time_point& tp);
    
    // Get difference in minutes
    static long minutesUntil(const std::chrono::system_clock::time_point& tp);
    
    // Generate show timings (for demo purposes)
    static std::vector<std::chrono::system_clock::time_point> 
        generateShowTimings(int days, int startHour, int intervalMinutes);
    
    // Check if two time ranges overlap
    static bool overlaps(const std::chrono::system_clock::time_point& start1,
                         const std::chrono::system_clock::time_point& end1,
                         const std::chrono::system_clock::time_point& start2,
                         const std::chrono::system_clock::time_point& end2);
};

#endif