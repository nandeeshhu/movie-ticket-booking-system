#ifndef USER_H
#define USER_H

#include <string>
#include <vector>
#include <memory>

class User {
private:
    std::string userId;
    std::string name;
    std::string email;
    std::string phone;
    std::vector<std::string> bookingHistory; // Store booking IDs

public:
    User(const std::string& name, const std::string& email, const std::string& phone);
    
    // Getters
    std::string getUserId() const;
    std::string getName() const;
    std::string getEmail() const;
    std::string getPhone() const;
    const std::vector<std::string>& getBookingHistory() const;
    
    // Booking management
    void addBooking(const std::string& bookingId);
    
    // Display
    void displayProfile() const;
};

#endif