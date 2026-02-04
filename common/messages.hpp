#ifndef MESSAGES_HPP
#define MESSAGES_HPP

#include <string>
#include <nlohmann/json.hpp>

using json = nlohmann::json;

// Structuri de date comune

struct ReservationRequest {
    std::string name;
    std::string cnp;
    int center_id;
    int workshop_id;
    std::string time; // format "HH:MM"
    
    NLOHMANN_DEFINE_TYPE_INTRUSIVE(ReservationRequest, name, cnp, center_id, workshop_id, time)
};

struct ReservationResponse {
    bool success;
    int reservation_id;
    std::string message;
    double amount;
    
    NLOHMANN_DEFINE_TYPE_INTRUSIVE(ReservationResponse, success, reservation_id, message, amount)
};

struct PaymentRequest {
    int reservation_id;
    std::string card_number; // simulat
    std::string cvv; // simulat
    
    NLOHMANN_DEFINE_TYPE_INTRUSIVE(PaymentRequest, reservation_id, card_number, cvv)
};

struct PaymentResponse {
    bool success;
    std::string message;
    int transaction_id;
    
    NLOHMANN_DEFINE_TYPE_INTRUSIVE(PaymentResponse, success, message, transaction_id)
};

struct CancellationRequest {
    int reservation_id;
    std::string cnp;
    
    NLOHMANN_DEFINE_TYPE_INTRUSIVE(CancellationRequest, reservation_id, cnp)
};

struct CancellationResponse {
    bool success;
    std::string message;
    double refund_amount;
    
    NLOHMANN_DEFINE_TYPE_INTRUSIVE(CancellationResponse, success, message, refund_amount)
};

enum class ReservationStatus {
    PENDING,    // REZERVARE
    PAID,       // PLĂTITĂ
    EXPIRED,    // Expirată
    CANCELLED   // Anulată
};

struct Reservation {
    int id;
    std::string name;
    std::string cnp;
    int center_id;
    int workshop_id;
    std::string time_slot;
    ReservationStatus status;
    std::chrono::system_clock::time_point created_at;
    
    std::string to_file_string() const;
    static Reservation from_file_string(const std::string& line);
};

enum class TransactionType {
    PAYMENT,    // încasare
    REFUND      // ramburs
};

struct Transaction {
    int id;
    int reservation_id;
    TransactionType type;
    double amount;
    std::chrono::system_clock::time_point timestamp;
    
    std::string to_file_string() const;
    static Transaction from_file_string(const std::string& line);
};

struct Workshop {
    int id;
    std::string name;
    double cost;
    int duration_minutes;
    
    Workshop(int id, std::string name, double cost, int duration)
        : id(id), name(std::move(name)), cost(cost), duration_minutes(duration) {}
};

struct Center {
    int id;
    std::string name;
    std::map<int, int> workshop_capacities; // workshop_id -> capacity
    
    Center(int id, std::string name) : id(id), name(std::move(name)) {}
};

#endif 