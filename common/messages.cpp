#include "messages.hpp"
#include <sstream>
#include <iomanip>

std::string Reservation::to_file_string() const {
    std::ostringstream oss;
    auto time_t = std::chrono::system_clock::to_time_t(created_at);
    
    oss << id << "|"
        << name << "|"
        << cnp << "|"
        << center_id << "|"
        << workshop_id << "|"
        << time_slot << "|"
        << static_cast<int>(status) << "|"
        << time_t;
    
    return oss.str();
}

Reservation Reservation::from_file_string(const std::string& line) {
    Reservation res;
    std::istringstream iss(line);
    std::string token;
    
    std::getline(iss, token, '|');
    res.id = std::stoi(token);
    
    std::getline(iss, res.name, '|');
    std::getline(iss, res.cnp, '|');
    
    std::getline(iss, token, '|');
    res.center_id = std::stoi(token);
    
    std::getline(iss, token, '|');
    res.workshop_id = std::stoi(token);
    
    std::getline(iss, res.time_slot, '|');
    
    std::getline(iss, token, '|');
    res.status = static_cast<ReservationStatus>(std::stoi(token));
    
    std::getline(iss, token, '|');
    std::time_t time_t = std::stoll(token);
    res.created_at = std::chrono::system_clock::from_time_t(time_t);
    
    return res;
}

std::string Transaction::to_file_string() const {
    std::ostringstream oss;
    auto time_t = std::chrono::system_clock::to_time_t(timestamp);
    
    oss << id << "|"
        << reservation_id << "|"
        << static_cast<int>(type) << "|"
        << std::fixed << std::setprecision(2) << amount << "|"
        << time_t;
    
    return oss.str();
}

Transaction Transaction::from_file_string(const std::string& line) {
    Transaction trans;
    std::istringstream iss(line);
    std::string token;
    
    std::getline(iss, token, '|');
    trans.id = std::stoi(token);
    
    std::getline(iss, token, '|');
    trans.reservation_id = std::stoi(token);
    
    std::getline(iss, token, '|');
    trans.type = static_cast<TransactionType>(std::stoi(token));
    
    std::getline(iss, token, '|');
    trans.amount = std::stod(token);
    
    std::getline(iss, token, '|');
    std::time_t time_t = std::stoll(token);
    trans.timestamp = std::chrono::system_clock::from_time_t(time_t);
    
    return trans;
}