#ifndef ID_GENERATOR_H
#define ID_GENERATOR_H

#include <string>
#include <atomic>
#include <mutex>

class IdGenerator {
private:
    static IdGenerator* instance;
    static std::mutex instanceMutex;
    
    std::atomic<uint64_t> bookingCounter;
    std::atomic<uint64_t> userCounter;
    std::atomic<uint64_t> showCounter;
    
    IdGenerator() : bookingCounter(1000), userCounter(5000), showCounter(2000) {}
    
public:
    static IdGenerator* getInstance();
    
    std::string generateBookingId();
    std::string generateUserId();
    std::string generateShowId();
    std::string generatePaymentId();
    
    // Prefix-based ID generation
    std::string generateId(const std::string& prefix);
};

#endif