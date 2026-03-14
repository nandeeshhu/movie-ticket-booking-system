#ifndef CONFIG_H
#define CONFIG_H

#include <string>
#include <chrono>

class Config {
private:
    static Config* instance;
    
    // Configuration parameters
    int seatLockTimeoutMinutes;
    int maxSeatsPerBooking;
    bool enableConcurrencyLogging;
    double taxRate;
    std::string currencySymbol;
    
    Config();

public:
    static Config* getInstance();
    
    // Getters
    int getSeatLockTimeoutMinutes() const;
    int getMaxSeatsPerBooking() const;
    bool isConcurrencyLoggingEnabled() const;
    double getTaxRate() const;
    std::string getCurrencySymbol() const;
    
    // Setters (for runtime configuration)
    void setSeatLockTimeoutMinutes(int minutes);
    void setMaxSeatsPerBooking(int max);
    
    // Load from file (optional)
    bool loadFromFile(const std::string& filename);
};

#endif