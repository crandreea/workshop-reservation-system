#include "ReservationManager.hpp"
#include <fstream>
#include <sstream>
#include <iostream>
#include <iomanip>
#include <algorithm>

ReservationManager::ReservationManager(const std::vector<Workshop>& ws, 
                                       const std::vector<Center>& cs)
    : workshops(ws), centers(cs) {
    loadFromFiles();
}

ReservationResponse ReservationManager::createReservation(const ReservationRequest& req) {
    std::unique_lock lock(rw_mutex);
    
    ReservationResponse response;
    
    // Verifică dacă centrul și atelierul există
    auto* center = getCenter(req.center_id);
    auto* workshop = getWorkshop(req.workshop_id);
    
    if (!center || !workshop) {
        response.success = false;
        response.message = "Centru sau atelier invalid";
        response.reservation_id = -1;
        return response;
    }
    
    // Verifică disponibilitate
    if (!isTimeSlotAvailable(req.center_id, req.workshop_id, req.time)) {
        response.success = false;
        response.message = "Locurile sunt ocupate la ora solicitată";
        response.reservation_id = -1;
        return response;
    }
    
    // Creează rezervare
    Reservation reservation;
    reservation.id = next_reservation_id++;
    reservation.name = req.name;
    reservation.cnp = req.cnp;
    reservation.center_id = req.center_id;
    reservation.workshop_id = req.workshop_id;
    reservation.time_slot = req.time;
    reservation.status = ReservationStatus::PENDING;
    reservation.created_at = std::chrono::system_clock::now();
    
    reservations[reservation.id] = reservation;
    
    response.success = true;
    response.reservation_id = reservation.id;
    response.message = "Rezervare reușită. Vă rugăm efectuați plata în 15 secunde.";
    response.amount = workshop->cost;
    
    saveToFiles();
    
    std::cout << "[ReservationManager] Rezervare creată: ID=" << reservation.id 
              << " pentru " << req.name << std::endl;
    
    return response;
}

PaymentResponse ReservationManager::processPayment(const PaymentRequest& req) {
    std::unique_lock lock(rw_mutex);
    
    PaymentResponse response;
    
    auto it = reservations.find(req.reservation_id);
    if (it == reservations.end()) {
        response.success = false;
        response.message = "Rezervare inexistentă";
        response.transaction_id = -1;
        return response;
    }
    
    Reservation& reservation = it->second;
    
    if (reservation.status == ReservationStatus::EXPIRED) {
        response.success = false;
        response.message = "Rezervarea a expirat";
        response.transaction_id = -1;
        return response;
    }
    
    if (reservation.status == ReservationStatus::PAID) {
        response.success = false;
        response.message = "Rezervarea este deja plătită";
        response.transaction_id = -1;
        return response;
    }
    
    // Procesează plata
    reservation.status = ReservationStatus::PAID;
    
    // Creează tranzacție
    Transaction transaction;
    transaction.id = next_transaction_id++;
    transaction.reservation_id = req.reservation_id;
    transaction.type = TransactionType::PAYMENT;
    
    auto* workshop = getWorkshop(reservation.workshop_id);
    transaction.amount = workshop ? workshop->cost : 0.0;
    transaction.timestamp = std::chrono::system_clock::now();
    
    transactions[transaction.id] = transaction;
    
    response.success = true;
    response.message = "Plată procesată cu succes";
    response.transaction_id = transaction.id;
    
    saveToFiles();
    
    std::cout << "[ReservationManager] Plată procesată: Rezervare ID=" 
              << req.reservation_id << ", Tranzacție ID=" << transaction.id << std::endl;
    
    return response;
}

CancellationResponse ReservationManager::cancelReservation(const CancellationRequest& req) {
    std::unique_lock lock(rw_mutex);
    
    CancellationResponse response;
    
    auto it = reservations.find(req.reservation_id);
    if (it == reservations.end()) {
        response.success = false;
        response.message = "Rezervare inexistentă";
        response.refund_amount = 0.0;
        return response;
    }
    
    Reservation& reservation = it->second;
    
    if (reservation.cnp != req.cnp) {
        response.success = false;
        response.message = "CNP incorect";
        response.refund_amount = 0.0;
        return response;
    }
    
    if (reservation.status != ReservationStatus::PAID) {
        response.success = false;
        response.message = "Doar rezervările plătite pot fi anulate cu ramburs";
        response.refund_amount = 0.0;
        return response;
    }
    
    // Anulează și rambursează
    reservation.status = ReservationStatus::CANCELLED;
    
    auto* workshop = getWorkshop(reservation.workshop_id);
    double refund = workshop ? workshop->cost : 0.0;
    
    Transaction transaction;
    transaction.id = next_transaction_id++;
    transaction.reservation_id = req.reservation_id;
    transaction.type = TransactionType::REFUND;
    transaction.amount = -refund;
    transaction.timestamp = std::chrono::system_clock::now();
    
    transactions[transaction.id] = transaction;
    
    response.success = true;
    response.message = "Rezervare anulată cu succes";
    response.refund_amount = refund;
    
    saveToFiles();
    
    std::cout << "[ReservationManager] Rezervare anulată: ID=" << req.reservation_id 
              << ", Ramburs=" << refund << std::endl;
    
    return response;
}

void ReservationManager::markExpiredReservations(int timeout_seconds) {
    std::unique_lock lock(rw_mutex);
    
    auto now = std::chrono::system_clock::now();
    int expired_count = 0;
    
    for (auto& [id, reservation] : reservations) {
        if (reservation.status == ReservationStatus::PENDING) {
            auto elapsed = std::chrono::duration_cast<std::chrono::seconds>(
                now - reservation.created_at).count();
            
            if (elapsed > timeout_seconds) {
                reservation.status = ReservationStatus::EXPIRED;
                expired_count++;
            }
        }
    }
    
    if (expired_count > 0) {
        saveToFiles();
        std::cout << "[ReservationManager] Marcat " << expired_count 
                  << " rezervări ca expirate" << std::endl;
    }
}

ReservationManager::VerificationReport ReservationManager::performPeriodicCheck() {
    std::unique_lock lock(rw_mutex);
    
    VerificationReport report;
    report.timestamp = std::chrono::system_clock::now();
    report.total_paid = 0;
    report.total_pending = 0;
    
    // 1. Calculează solduri per centru
    std::map<int, double> center_sums;
    for (const auto& [id, trans] : transactions) {
        auto it = reservations.find(trans.reservation_id);
        if (it != reservations.end()) {
            center_sums[it->second.center_id] += trans.amount;
        }
    }
    report.center_totals = center_sums;
    
    // 2. Identifică rezervări expirate sau pending
    for (const auto& [id, res] : reservations) {
        if (res.status == ReservationStatus::EXPIRED) {
            report.expired_reservations.push_back(
                "Rezervare " + std::to_string(id) + " (expirată)"
            );
        } else if (res.status == ReservationStatus::PENDING) {
            report.total_pending++;
        } else if (res.status == ReservationStatus::PAID) {
            report.total_paid++;
        }
    }
    
    // 3. Verifică suprapuneri de capacitate
    for (const auto& center : centers) {
        for (const auto& [workshop_id, capacity] : center.workshop_capacities) {
            // Verifică fiecare interval de timp posibil (09:00 - 17:00)
            for (int hour = 9; hour < 17; hour++) {
                for (int minute = 0; minute < 60; minute += 30) {
                    std::ostringstream time_str;
                    time_str << std::setfill('0') << std::setw(2) << hour 
                             << ":" << std::setfill('0') << std::setw(2) << minute;
                    
                    int occupancy = getOccupancy(center.id, workshop_id, time_str.str());
                    
                    if (occupancy > capacity) {
                        std::ostringstream error;
                        error << "EROARE: Centru " << center.id 
                              << ", Atelier " << workshop_id 
                              << ", Ora " << time_str.str()
                              << " - Ocupare=" << occupancy 
                              << " > Capacitate=" << capacity;
                        report.capacity_errors.push_back(error.str());
                    }
                }
            }
        }
    }
    
    return report;
}

void ReservationManager::saveVerificationReport(const VerificationReport& report, 
                                                const std::string& filename) {
    std::ofstream file(filename, std::ios::app);
    if (!file.is_open()) {
        std::cerr << "[ReservationManager] Eroare la deschiderea " << filename << std::endl;
        return;
    }
    
    file << "========================================\n";
    file << "RAPORT VERIFICARE PERIODICĂ\n";
    file << "Timestamp: " << formatTimestamp(report.timestamp) << "\n";
    file << "========================================\n\n";
    
    file << "SOLDURI PER CENTRU:\n";
    for (const auto& [center_id, total] : report.center_totals) {
        file << "  Centru " << center_id << ": " << total << " RON\n";
    }
    file << "\n";
    
    file << "STATISTICI REZERVĂRI:\n";
    file << "  Total plătite: " << report.total_paid << "\n";
    file << "  Total pending: " << report.total_pending << "\n";
    file << "  Total expirate: " << report.expired_reservations.size() << "\n";
    file << "\n";
    
    if (!report.expired_reservations.empty()) {
        file << "REZERVĂRI EXPIRATE:\n";
        for (const auto& exp : report.expired_reservations) {
            file << "  " << exp << "\n";
        }
        file << "\n";
    }
    
    if (!report.capacity_errors.empty()) {
        file << "ERORI DE CAPACITATE:\n";
        for (const auto& error : report.capacity_errors) {
            file << "  " << error << "\n";
        }
        file << "\n";
    } else {
        file << "Nu s-au detectat erori de capacitate.\n\n";
    }
    
    file << "========================================\n\n";
    file.close();
    
    std::cout << "[ReservationManager] Raport salvat în " << filename << std::endl;
}

void ReservationManager::loadFromFiles() {
    // Load reservations
    std::ifstream res_file("data/reservations.txt");
    if (res_file.is_open()) {
        std::string line;
        while (std::getline(res_file, line)) {
            if (!line.empty()) {
                try {
                    Reservation res = Reservation::from_file_string(line);
                    reservations[res.id] = res;
                    if (res.id >= next_reservation_id)
                        next_reservation_id = res.id + 1;
                } catch (...) {
                    std::cerr << "[ReservationManager] Eroare la parsarea rezervării" << std::endl;
                }
            }
        }
        res_file.close();
        std::cout << "[ReservationManager] Încărcate " << reservations.size() 
                  << " rezervări" << std::endl;
    }
    
    // Load transactions
    std::ifstream trans_file("data/transactions.txt");
    if (trans_file.is_open()) {
        std::string line;
        while (std::getline(trans_file, line)) {
            if (!line.empty()) {
                try {
                    Transaction trans = Transaction::from_file_string(line);
                    transactions[trans.id] = trans;
                    if (trans.id >= next_transaction_id)
                        next_transaction_id = trans.id + 1;
                } catch (...) {
                    std::cerr << "[ReservationManager] Eroare la parsarea tranzacției" << std::endl;
                }
            }
        }
        trans_file.close();
        std::cout << "[ReservationManager] Încărcate " << transactions.size() 
                  << " tranzacții" << std::endl;
    }
}

void ReservationManager::saveToFiles() {
    // Save reservations
    std::ofstream res_file("data/reservations.txt");
    if (res_file.is_open()) {
        for (const auto& [id, res] : reservations) {
            res_file << res.to_file_string() << "\n";
        }
        res_file.close();
    }
    
    // Save transactions
    std::ofstream trans_file("data/transactions.txt");
    if (trans_file.is_open()) {
        for (const auto& [id, trans] : transactions) {
            trans_file << trans.to_file_string() << "\n";
        }
        trans_file.close();
    }
}

bool ReservationManager::isTimeSlotAvailable(int center_id, int workshop_id, 
                                             const std::string& time) {
    int occupancy = getOccupancy(center_id, workshop_id, time);
    
    auto* center = getCenter(center_id);
    if (!center) return false;
    
    auto it = center->workshop_capacities.find(workshop_id);
    if (it == center->workshop_capacities.end()) return false;
    
    return occupancy < it->second;
}

int ReservationManager::getOccupancy(int center_id, int workshop_id, 
                                     const std::string& time) {
    int count = 0;
    for (const auto& [id, res] : reservations) {
        if (res.center_id == center_id && 
            res.workshop_id == workshop_id &&
            res.time_slot == time &&
            res.status == ReservationStatus::PAID) {
            count++;
        }
    }
    return count;
}

Workshop* ReservationManager::getWorkshop(int id) {
    for (auto& w : workshops) {
        if (w.id == id) return &w;
    }
    return nullptr;
}

Center* ReservationManager::getCenter(int id) {
    for (auto& c : centers) {
        if (c.id == id) return &c;
    }
    return nullptr;
}

std::string ReservationManager::formatTimestamp(
    const std::chrono::system_clock::time_point& tp) const {
    auto time_t = std::chrono::system_clock::to_time_t(tp);
    std::ostringstream oss;
    oss << std::put_time(std::localtime(&time_t), "%Y-%m-%d %H:%M:%S");
    return oss.str();
}

int ReservationManager::getTotalReservations() const {
    std::shared_lock lock(rw_mutex);
    return reservations.size();
}

int ReservationManager::getPaidReservations() const {
    std::shared_lock lock(rw_mutex);
    int count = 0;
    for (const auto& [id, res] : reservations) {
        if (res.status == ReservationStatus::PAID) count++;
    }
    return count;
}