#ifndef RESERVATION_MANAGER_HPP
#define RESERVATION_MANAGER_HPP

#include "../../common/messages.hpp"
#include <map>
#include <vector>
#include <shared_mutex>
#include <atomic>
#include <chrono>

class ReservationManager {
public:
    ReservationManager(const std::vector<Workshop>& workshops, 
                      const std::vector<Center>& centers);
    
    // Operații principale
    ReservationResponse createReservation(const ReservationRequest& req);
    PaymentResponse processPayment(const PaymentRequest& req);
    CancellationResponse cancelReservation(const CancellationRequest& req);
    
    // Timeout management
    void markExpiredReservations(int timeout_seconds);
    
    // Verificare periodică
    struct VerificationReport {
        std::chrono::system_clock::time_point timestamp;
        std::map<int, double> center_totals;
        std::vector<std::string> expired_reservations;
        std::vector<std::string> capacity_errors;
        int total_paid;
        int total_pending;
    };
    
    VerificationReport performPeriodicCheck();
    void saveVerificationReport(const VerificationReport& report, const std::string& filename);
    
    // Persistență
    void loadFromFiles();
    void saveToFiles();
    
    // Getters pentru statistici
    int getTotalReservations() const;
    int getPaidReservations() const;

private:
    mutable std::shared_mutex rw_mutex;
    
    std::map<int, Reservation> reservations;
    std::map<int, Transaction> transactions;
    
    std::atomic<int> next_reservation_id{1};
    std::atomic<int> next_transaction_id{1};
    
    std::vector<Workshop> workshops;
    std::vector<Center> centers;
    
    // Helper functions
    bool isTimeSlotAvailable(int center_id, int workshop_id, const std::string& time);
    int getOccupancy(int center_id, int workshop_id, const std::string& time);
    Workshop* getWorkshop(int id);
    Center* getCenter(int id);
    std::string formatTimestamp(const std::chrono::system_clock::time_point& tp) const;
};

#endif // RESERVATION_MANAGER_HPP