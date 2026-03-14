#include "models/User.h"
#include <sstream>
#include <iostream>

User::User(const std::string& name, const std::string& email, const std::string& phone)
    : name(name)
    , email(email)
    , phone(phone) {
    std::ostringstream oss;
    oss << "USR_" << name.substr(0, 3) << "_" << std::to_string(rand() % 10000);
    userId = oss.str();
}

std::string User::getUserId() const {
    return userId;
}

std::string User::getName() const {
    return name;
}

std::string User::getEmail() const {
    return email;
}

std::string User::getPhone() const {
    return phone;
}

const std::vector<std::string>& User::getBookingHistory() const {
    return bookingHistory;
}

void User::addBooking(const std::string& bookingId) {
    bookingHistory.push_back(bookingId);
}

void User::displayProfile() const {
    std::cout << "\n=== User Profile ===\n";
    std::cout << "Name: " << name << "\n";
    std::cout << "Email: " << email << "\n";
    std::cout << "Phone: " << phone << "\n";
    std::cout << "Total Bookings: " << bookingHistory.size() << "\n";
}