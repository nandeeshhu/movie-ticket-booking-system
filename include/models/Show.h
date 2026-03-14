#ifndef SHOW_H
#define SHOW_H

#include "Movie.h"
#include "Screen.h"
#include <string>
#include <memory>
#include <chrono>
#include <vector>

class Show {
private:
    std::string showId;
    std::shared_ptr<Movie> movie;
    std::shared_ptr<Screen> screen;
    std::chrono::system_clock::time_point startTime;
    std::chrono::system_clock::time_point endTime;
    double basePrice;
    
public:
    Show(const std::shared_ptr<Movie>& movie, 
         const std::shared_ptr<Screen>& screen,
         const std::chrono::system_clock::time_point& startTime,
         double basePrice);
    
    // Getters
    std::string getShowId() const;
    std::shared_ptr<Movie> getMovie() const;
    std::shared_ptr<Screen> getScreen() const;
    std::chrono::system_clock::time_point getStartTime() const;
    std::chrono::system_clock::time_point getEndTime() const;
    double getBasePrice() const;
    
    // Seat management
    std::shared_ptr<Seat> getSeat(const std::string& seatId);
    std::vector<std::shared_ptr<Seat>> getAllSeats();
    std::vector<std::shared_ptr<Seat>> getAvailableSeats();
    
    // Show info
    std::string getFormattedTime() const;
    bool isRunning() const;
};

#endif