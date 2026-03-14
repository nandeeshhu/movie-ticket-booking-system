#ifndef BOOKING_SERVICE_H
#define BOOKING_SERVICE_H

#include "models/Booking.h"
#include "models/User.h"
#include "models/Show.h"
#include "services/SeatLockService.h"
#include <string>
#include <memory>
#include <unordered_map>
#include <mutex>

class BookingService {
private:
    static BookingService* instance;
    static std::mutex instanceMutex;
    
    std::unordered_map<std::string, std::shared_ptr<Booking>> bookings;
    std::shared_mutex bookingsMutex;
    
    BookingService() = default;

public:
    static BookingService* getInstance();
    
    // Create a new booking
    std::shared_ptr<Booking> createBooking(const std::shared_ptr<User>& user,
                                           const std::shared_ptr<Show>& show,
                                           const std::vector<std::string>& seatIds);
    
    // Confirm booking (after payment)
    bool confirmBooking(const std::string& bookingId);
    
    // Cancel booking
    bool cancelBooking(const std::string& bookingId);
    
    // Get booking details
    std::shared_ptr<Booking> getBooking(const std::string& bookingId);
    
    // Get user's bookings
    std::vector<std::shared_ptr<Booking>> getUserBookings(const std::string& userId);
    
    // Process expired bookings
    void processExpiredBookings();
    
    // Check if booking exists
    bool bookingExists(const std::string& bookingId);
};

#endif