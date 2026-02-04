#include "ThreadPool.hpp"
#include "ReservationManager.hpp"
#include "HTTPServer.hpp"
#include <iostream>
#include <thread>
#include <csignal>
#include <atomic>
#include <fstream>

std::atomic<bool> running{true};

void signalHandler(int signal) {
    if (signal == SIGINT || signal == SIGTERM) {
        std::cout << "\n[Main] Received shutdown signal..." << std::endl;
        running = false;
    }
}

void createDataDirectory() {
    system("mkdir -p data");
    system("mkdir -p data/logs");
}

void periodicCheckThread(std::shared_ptr<ReservationManager> manager, 
                        int check_interval_seconds,
                        int payment_timeout_seconds) {
    std::string log_filename = "data/logs/verification_" + 
                               std::to_string(check_interval_seconds) + "s.log";
    
    std::cout << "[PeriodicChecker] Started with interval=" << check_interval_seconds 
              << "s, timeout=" << payment_timeout_seconds << "s" << std::endl;
    
    while (running) {
        std::this_thread::sleep_for(std::chrono::seconds(check_interval_seconds));
        
        if (!running) break;
        
        std::cout << "[PeriodicChecker] Running verification check..." << std::endl;
        
        // Marchează rezervările expirate
        manager->markExpiredReservations(payment_timeout_seconds);
        
        // Efectuează verificarea periodică
        auto report = manager->performPeriodicCheck();
        
        // Salvează raportul
        manager->saveVerificationReport(report, log_filename);
        
        std::cout << "[PeriodicChecker] Check complete. "
                  << "Paid: " << report.total_paid 
                  << ", Pending: " << report.total_pending
                  << ", Errors: " << report.capacity_errors.size() << std::endl;
    }
    
    std::cout << "[PeriodicChecker] Stopped" << std::endl;
}

int main(int argc, char* argv[]) {
    // Parametri configurabili
    const int PORT = 8080;
    const int THREAD_POOL_SIZE = 8;
    const int CHECK_INTERVAL = (argc > 1) ? std::stoi(argv[1]) : 10; // 5 sau 10 secunde
    const int PAYMENT_TIMEOUT = 15; // secunde
    
    std::cout << "========================================" << std::endl;
    std::cout << "Workshop Reservation Server" << std::endl;
    std::cout << "========================================" << std::endl;
    std::cout << "Port: " << PORT << std::endl;
    std::cout << "Thread pool size: " << THREAD_POOL_SIZE << std::endl;
    std::cout << "Periodic check interval: " << CHECK_INTERVAL << "s" << std::endl;
    std::cout << "Payment timeout: " << PAYMENT_TIMEOUT << "s" << std::endl;
    std::cout << "========================================\n" << std::endl;
    
    // Setup signal handlers
    signal(SIGINT, signalHandler);
    signal(SIGTERM, signalHandler);
    
    // Creează directoarele necesare
    createDataDirectory();
    
    // Configurare centre și ateliere
    std::vector<Workshop> workshops = {
        Workshop(1, "Arta Ceramicii", 150.0, 120),
        Workshop(2, "Pictură", 120.0, 90),
        Workshop(3, "Fotografie", 180.0, 120),
        Workshop(4, "Sculptură", 200.0, 150)
    };
    
    std::vector<Center> centers;
    for (int i = 1; i <= 3; i++) {
        Center center(i, "Centru Cultural " + std::to_string(i));
        center.workshop_capacities[1] = 5;
        center.workshop_capacities[2] = 3;
        center.workshop_capacities[3] = 4;
        center.workshop_capacities[4] = 6;
        centers.push_back(center);
    }
    
    // Inițializare componente
    auto thread_pool = std::make_shared<ThreadPool>(THREAD_POOL_SIZE);
    auto reservation_manager = std::make_shared<ReservationManager>(workshops, centers);
    
    // Start periodic checker în thread separat
    std::thread checker_thread(periodicCheckThread, reservation_manager, 
                               CHECK_INTERVAL, PAYMENT_TIMEOUT);
    
    // Start HTTP server
    HTTPServer http_server(PORT, thread_pool, reservation_manager);
    
    std::thread server_thread([&http_server]() {
        http_server.start();
    });
    
    std::cout << "[Main] Server running. Press Ctrl+C to stop." << std::endl;
    
    // Așteaptă semnalul de oprire
    while (running) {
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
    
    // Oprire gracefully
    std::cout << "[Main] Shutting down..." << std::endl;
    
    http_server.stop();
    
    if (server_thread.joinable()) {
        server_thread.join();
    }
    
    if (checker_thread.joinable()) {
        checker_thread.join();
    }
    
    // Salvare finală
    reservation_manager->saveToFiles();
    
    std::cout << "[Main] Statistics:" << std::endl;
    std::cout << "  Total requests: " << http_server.getTotalRequests() << std::endl;
    std::cout << "  Successful: " << http_server.getSuccessfulRequests() << std::endl;
    std::cout << "  Total reservations: " << reservation_manager->getTotalReservations() << std::endl;
    std::cout << "  Paid reservations: " << reservation_manager->getPaidReservations() << std::endl;
    
    std::cout << "\n[Main] Server stopped. Goodbye!" << std::endl;
    
    return 0;
}