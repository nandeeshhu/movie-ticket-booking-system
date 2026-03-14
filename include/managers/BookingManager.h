#ifndef BOOKING_MANAGER_H
#define BOOKING_MANAGER_H

#include "models/Booking.h"
#include "models/User.h"
#include "models/Show.h"
#include <memory>
#include <vector>
#include <unordered_map>
#include <shared_mutex>
#include <functional>

/**
 * Manages booking lifecycle and business rules
 * Handles booking validation, pricing, and history
 */
class BookingManager {
private:
    static BookingManager* instance;
    static std::mutex instanceMutex;
    
    // Active bookings by ID
    std::unordered_map<std::string, std::shared_ptr<Booking>> bookings;
    
    // Indexes for quick lookup
    std::unordered_map<std::string, std::vector<std::string>> userBookings;
    std::unordered_map<std::string, std::vector<std::string>> showBookings;
    
    std::shared_mutex bookingsMutex;
    
    BookingManager() = default;
    
    // Calculate price with taxes and discounts
    double calculateFinalPrice(double basePrice, int seatCount, const std::shared_ptr<User>& user);

public:
    static BookingManager* getInstance();
    
    // Create new booking
    std::shared_ptr<Booking> createBooking(const std::shared_ptr<User>& user,
                                           const std::shared_ptr<Show>& show,
                                           const std::vector<std::shared_ptr<Seat>>& seats);
    
    // Process payment and confirm booking
    bool processPayment(const std::string& bookingId, const std::string& paymentMethod);
    
    // Cancel booking
    bool cancelBooking(const std::string& bookingId, const std::string& reason = "");
    
    // Get booking details
    std::shared_ptr<Booking> getBooking(const std::string& bookingId);
    
    // Get user's booking history
    std::vector<std::shared_ptr<Booking>> getUserBookings(const std::string& userId, 
                                                          int limit = 10);
    
    // Get show's bookings
    std::vector<std::shared_ptr<Booking>> getShowBookings(const std::string& showId);
    
    // Apply discount/coupon
    bool applyDiscount(const std::string& bookingId, const std::string& couponCode);
    
    // Send booking confirmation (email/SMS)
    bool sendConfirmation(const std::string& bookingId, 
                          const std::function<void(const std::string&)>& sendCallback);
    
    // Generate booking report
    std::string generateBookingReport(const std::string& bookingId);
    
    // Cancel all bookings for a show (if show cancelled)
    int cancelShowBookings(const std::string& showId, const std::string& reason);
    
    // Check if user has active bookings for a show
    bool hasActiveBooking(const std::string& userId, const std::string& showId);
};

#endif