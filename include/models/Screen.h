#ifndef SCREEN_H
#define SCREEN_H

#include "Seat.h"
#include <string>
#include <vector>
#include <memory>
#include <unordered_map>

class Screen {
private:
    std::string screenId;
    std::string screenName;
    int totalSeats;
    std::vector<std::shared_ptr<Seat>> seats;
    
    // Map for quick seat lookup
    std::unordered_map<std::string, std::shared_ptr<Seat>> seatMap;

public:
    Screen(const std::string& screenName);
    
    // Add seats in bulk
    void addSeats(int rows, int cols, SeatType type, double price);
    void addSeat(const std::shared_ptr<Seat>& seat);
    
    // Getters
    std::string getScreenId() const;
    std::string getScreenName() const;
    int getTotalSeats() const;
    
    // Seat management
    std::shared_ptr<Seat> getSeat(const std::string& seatId);
    std::vector<std::shared_ptr<Seat>> getAllSeats() const;
    std::vector<std::shared_ptr<Seat>> getAvailableSeats() const;
    
    // Display
    void displaySeatLayout() const;
};

#endif