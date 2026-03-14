#ifndef BOOKING_H
#define BOOKING_H

#include "User.h"
#include "Show.h"
#include "Seat.h"
#include <string>
#include <memory>
#include <vector>
#include <chrono>

enum class BookingStatus {
    PENDING,
    CONFIRMED,
    CANCELLED,
    FAILED
};

class Booking {
private:
    std::string bookingId;
    std::shared_ptr<User> user;
    std::shared_ptr<Show> show;
    std::vector<std::shared_ptr<Seat>> seats;
    BookingStatus status;
    double totalAmount;
    std::chrono::system_clock::time_point bookingTime;
    std::chrono::system_clock::time_point paymentDeadline;

public:
    Booking(const std::shared_ptr<User>& user, 
            const std::shared_ptr<Show>& show,
            const std::vector<std::shared_ptr<Seat>>& seats);
    
    // Getters
    std::string getBookingId() const;
    std::shared_ptr<User> getUser() const;
    std::shared_ptr<Show> getShow() const;
    std::vector<std::shared_ptr<Seat>> getSeats() const;
    BookingStatus getStatus() const;
    double getTotalAmount() const;
    std::chrono::system_clock::time_point getBookingTime() const;
    
    // Booking operations
    bool confirm();
    bool cancel();
    bool isPaymentPending() const;
    bool isExpired() const;
    
    // Display
    std::string toString() const;
    void printTicket() const;
};

#endif