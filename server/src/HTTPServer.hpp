#ifndef HTTP_SERVER_HPP
#define HTTP_SERVER_HPP

#include "ThreadPool.hpp"
#include "ReservationManager.hpp"
#include "httplib.h"
#include <memory>
#include <atomic>

class HTTPServer {
public:
    HTTPServer(int port, std::shared_ptr<ThreadPool> pool, 
               std::shared_ptr<ReservationManager> manager);
    
    void start();
    void stop();
    
    // Statistici
    uint64_t getTotalRequests() const { return total_requests.load(); }
    uint64_t getSuccessfulRequests() const { return successful_requests.load(); }

private:
    void setupRoutes();
    
    // Route handlers
    void handleReservation(const httplib::Request& req, httplib::Response& res);
    void handlePayment(const httplib::Request& req, httplib::Response& res);
    void handleCancellation(const httplib::Request& req, httplib::Response& res);
    void handleStatus(const httplib::Request& req, httplib::Response& res);
    
    int port;
    std::shared_ptr<ThreadPool> thread_pool;
    std::shared_ptr<ReservationManager> reservation_manager;
    std::unique_ptr<httplib::Server> server;
    
    std::atomic<uint64_t> total_requests{0};
    std::atomic<uint64_t> successful_requests{0};
};

#endif // HTTP_SERVER_HPP