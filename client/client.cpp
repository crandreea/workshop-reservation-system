#include "../../common/messages.hpp"
#include "httplib.h"
#include <iostream>
#include <random>
#include <thread>
#include <chrono>
#include <vector>
#include <iomanip>

class WorkshopClient {
public:
    WorkshopClient(const std::string& host, int port, int client_id)
        : host(host), port(port), client_id(client_id) {
        client = std::make_unique<httplib::Client>(host, port);
        client->set_connection_timeout(5, 0);
        client->set_read_timeout(10, 0);
    }
    
    void runTestScenario(int duration_seconds) {
        std::cout << "[Client " << client_id << "] Starting test scenario for " 
                  << duration_seconds << " seconds" << std::endl;
        
        auto start_time = std::chrono::steady_clock::now();
        auto end_time = start_time + std::chrono::seconds(duration_seconds);
        
        int request_count = 0;
        int successful_reservations = 0;
        int successful_payments = 0;
        int cancelled = 0;
        
        while (std::chrono::steady_clock::now() < end_time) {
            request_count++;
            
            // 1. Încearcă să faci o rezervare
            auto reservation_result = makeReservation();
            
            if (reservation_result.first) {
                successful_reservations++;
                int reservation_id = reservation_result.second;
                
                // Simulează un delay scurt înainte de plată (între 1-10 secunde)
                int payment_delay = getRandomInt(1, 10);
                std::this_thread::sleep_for(std::chrono::seconds(payment_delay));
                
                // 2. Încearcă să plătești (80% șansă să plătească efectiv)
                if (getRandomInt(1, 100) <= 80) {
                    if (makePayment(reservation_id)) {
                        successful_payments++;
                        
                        // 3. Mică șansă (10%) să anuleze după plată
                        if (getRandomInt(1, 100) <= 10) {
                            std::this_thread::sleep_for(std::chrono::seconds(1));
                            if (cancelReservation(reservation_id)) {
                                cancelled++;
                            }
                        }
                    }
                }
                // Altfel, lăsăm rezervarea să expire
            }
            
            // Așteaptă 2 secunde între cereri
            std::this_thread::sleep_for(std::chrono::seconds(2));
        }
        
        std::cout << "[Client " << client_id << "] Test completed:" << std::endl;
        std::cout << "  Total requests: " << request_count << std::endl;
        std::cout << "  Successful reservations: " << successful_reservations << std::endl;
        std::cout << "  Successful payments: " << successful_payments << std::endl;
        std::cout << "  Cancelled: " << cancelled << std::endl;
    }

private:
    std::string host;
    int port;
    int client_id;
    std::unique_ptr<httplib::Client> client;
    
    std::string generateCNP() {
        std::string cnp = "1";
        for (int i = 0; i < 12; i++) {
            cnp += std::to_string(getRandomInt(0, 9));
        }
        return cnp;
    }
    
    int getRandomInt(int min, int max) {
        static thread_local std::mt19937 generator(
            std::random_device{}() + std::hash<std::thread::id>{}(std::this_thread::get_id())
        );
        std::uniform_int_distribution<int> distribution(min, max);
        return distribution(generator);
    }
    
    std::string getRandomTime() {
        int hour = getRandomInt(9, 16); // 09:00 - 16:00
        int minute = (getRandomInt(0, 1) == 0) ? 0 : 30; // :00 sau :30
        
        std::ostringstream oss;
        oss << std::setfill('0') << std::setw(2) << hour 
            << ":" << std::setfill('0') << std::setw(2) << minute;
        return oss.str();
    }
    
    std::pair<bool, int> makeReservation() {
        ReservationRequest req;
        req.name = "Client_" + std::to_string(client_id);
        req.cnp = generateCNP();
        req.center_id = getRandomInt(1, 3);
        req.workshop_id = getRandomInt(1, 4);
        req.time = getRandomTime();
        
        json request_json = req;
        
        auto res = client->Post("/api/reserve", request_json.dump(), "application/json");
        
        if (res && res->status == 200) {
            try {
                auto response_json = json::parse(res->body);
                ReservationResponse response = response_json;
                
                if (response.success) {
                    std::cout << "[Client " << client_id << "] ✓ Rezervare reușită: ID=" 
                              << response.reservation_id << ", Cost=" << response.amount 
                              << " RON" << std::endl;
                    return {true, response.reservation_id};
                } else {
                    std::cout << "[Client " << client_id << "] ✗ Rezervare eșuată: " 
                              << response.message << std::endl;
                }
            } catch (...) {
                std::cout << "[Client " << client_id << "] ✗ Eroare la parsare răspuns rezervare" 
                          << std::endl;
            }
        } else {
            std::cout << "[Client " << client_id << "] ✗ Eroare de conexiune (rezervare)" 
                      << std::endl;
        }
        
        return {false, -1};
    }
    
    bool makePayment(int reservation_id) {
        PaymentRequest req;
        req.reservation_id = reservation_id;
        req.card_number = "1234567890123456";
        req.cvv = "123";
        
        json request_json = req;
        
        auto res = client->Post("/api/payment", request_json.dump(), "application/json");
        
        if (res && res->status == 200) {
            try {
                auto response_json = json::parse(res->body);
                PaymentResponse response = response_json;
                
                if (response.success) {
                    std::cout << "[Client " << client_id << "] ✓ Plată reușită pentru rezervare " 
                              << reservation_id << std::endl;
                    return true;
                } else {
                    std::cout << "[Client " << client_id << "] ✗ Plată eșuată: " 
                              << response.message << std::endl;
                }
            } catch (...) {
                std::cout << "[Client " << client_id << "] ✗ Eroare la parsare răspuns plată" 
                          << std::endl;
            }
        } else {
            std::cout << "[Client " << client_id << "] ✗ Eroare de conexiune (plată)" 
                      << std::endl;
        }
        
        return false;
    }
    
    bool cancelReservation(int reservation_id) {
        CancellationRequest req;
        req.reservation_id = reservation_id;
        req.cnp = generateCNP(); // În producție, ar trebui să fie același CNP
        
        json request_json = req;
        
        auto res = client->Post("/api/cancel", request_json.dump(), "application/json");
        
        if (res && res->status == 200) {
            try {
                auto response_json = json::parse(res->body);
                CancellationResponse response = response_json;
                
                if (response.success) {
                    std::cout << "[Client " << client_id << "] ✓ Anulare reușită pentru rezervare " 
                              << reservation_id << ", Ramburs=" << response.refund_amount 
                              << " RON" << std::endl;
                    return true;
                } else {
                    std::cout << "[Client " << client_id << "] ✗ Anulare eșuată: " 
                              << response.message << std::endl;
                }
            } catch (...) {
                std::cout << "[Client " << client_id << "] ✗ Eroare la parsare răspuns anulare" 
                          << std::endl;
            }
        } else {
            std::cout << "[Client " << client_id << "] ✗ Eroare de conexiune (anulare)" 
                      << std::endl;
        }
        
        return false;
    }
};

int main(int argc, char* argv[]) {
    std::string host = "127.0.0.1";
    int port = 8080;
    int client_id = 1;
    int duration = 120;
    
    if (argc >= 2) client_id = std::stoi(argv[1]);
    if (argc >= 3) duration = std::stoi(argv[2]);
    if (argc >= 4) host = argv[3];
    if (argc >= 5) port = std::stoi(argv[4]);
    
    std::cout << "Workshop Reservation Client" << std::endl;
    std::cout << "Client ID: " << client_id << std::endl;
    std::cout << "Server: " << host << ":" << port << std::endl;
    std::cout << "Duration: " << duration << " seconds" << std::endl;
    std::cout << "========================================\n" << std::endl;
    
    WorkshopClient client(host, port, client_id);
    client.runTestScenario(duration);
    
    std::cout << "\n[Client " << client_id << "] Finished." << std::endl;
    
    return 0;
}