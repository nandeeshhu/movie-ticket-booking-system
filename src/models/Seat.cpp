#include "models/Seat.h"
#include <sstream>

Seat::Seat(const std::string& row, int number, SeatType type, double price)
    : row(row)
    , number(number)
    , type(type)
    , price(price)
    , status(SeatStatus::AVAILABLE) {
    // Generate a unique seat ID
    std::ostringstream oss;
    oss << row << number << "_" << std::to_string(static_cast<int>(type));
    seatId = oss.str();
}

std::string Seat::getSeatId() const {
    return seatId;
}

std::string Seat::getRow() const {
    return row;
}

int Seat::getNumber() const {
    return number;
}

SeatType Seat::getType() const {
    return type;
}

SeatStatus Seat::getStatus() const {
    std::lock_guard<std::mutex> lock(seatMutex);
    return status;
}

double Seat::getPrice() const {
    return price;
}

bool Seat::lock() {
    std::lock_guard<std::mutex> lock(seatMutex);
    if (status == SeatStatus::AVAILABLE) {
        status = SeatStatus::LOCKED;
        return true;
    }
    return false;
}

bool Seat::book() {
    std::lock_guard<std::mutex> lock(seatMutex);
    if (status == SeatStatus::LOCKED) {
        status = SeatStatus::BOOKED;
        return true;
    }
    return false;
}

void Seat::release() {
    std::lock_guard<std::mutex> lock(seatMutex);
    if (status == SeatStatus::LOCKED) {
        status = SeatStatus::AVAILABLE;
    }
}

bool Seat::isAvailable() const {
    std::lock_guard<std::mutex> lock(seatMutex);
    return status == SeatStatus::AVAILABLE;
}

std::string Seat::toString() const {
    std::lock_guard<std::mutex> lock(seatMutex);
    std::ostringstream oss;
    oss << "Seat[" << row << number << ", Type: " 
        << static_cast<int>(type) << ", Status: " 
        << static_cast<int>(status) << ", Price: ₹" << price << "]";
    return oss.str();
}