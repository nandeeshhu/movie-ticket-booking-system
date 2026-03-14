#ifndef SEAT_H
#define SEAT_H

#include <string>
#include <mutex>
#include <memory>
#include <iostream>

enum class SeatType {
    NORMAL,
    PREMIUM,
    VIP
};

enum class SeatStatus {
    AVAILABLE,
    LOCKED,
    BOOKED
};

class Seat {
private:
    std::string seatId;
    std::string row;
    int number;
    SeatType type;
    SeatStatus status;
    double price;
    
    // For concurrency control
    mutable std::mutex seatMutex;

public:
    Seat(const std::string& row, int number, SeatType type, double price);
    
    // Getters
    std::string getSeatId() const;
    std::string getRow() const;
    int getNumber() const;
    SeatType getType() const;
    SeatStatus getStatus() const;
    double getPrice() const;
    
    // Seat operations with thread safety
    bool lock();
    bool book();
    void release();
    bool isAvailable() const;
    
    // For debugging
    std::string toString() const;
};
#endif
