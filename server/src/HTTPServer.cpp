#include "HTTPServer.hpp"
#include <iostream>

HTTPServer::HTTPServer(int p, std::shared_ptr<ThreadPool> pool, 
                       std::shared_ptr<ReservationManager> manager)
    : port(p), thread_pool(pool), reservation_manager(manager) {
    server = std::make_unique<httplib::Server>();
    setupRoutes();
}

void HTTPServer::setupRoutes() {
    // Middleware pentru logging
    server->set_logger([this](const httplib::Request& req, const httplib::Response& res) {
        std::cout << "[HTTP] " << req.method << " " << req.path 
                  << " - Status: " << res.status << std::endl;
    });
    
    // CORS headers
    server->set_post_routing_handler([](const httplib::Request&, httplib::Response& res) {
        res.set_header("Access-Control-Allow-Origin", "*");
        res.set_header("Access-Control-Allow-Methods", "GET, POST, OPTIONS");
        res.set_header("Access-Control-Allow-Headers", "Content-Type");
    });
    
    // Routes
    server->Post("/api/reserve", [this](const httplib::Request& req, httplib::Response& res) {
        handleReservation(req, res);
    });
    
    server->Post("/api/payment", [this](const httplib::Request& req, httplib::Response& res) {
        handlePayment(req, res);
    });
    
    server->Post("/api/cancel", [this](const httplib::Request& req, httplib::Response& res) {
        handleCancellation(req, res);
    });
    
    server->Get("/api/status", [this](const httplib::Request& req, httplib::Response& res) {
        handleStatus(req, res);
    });
    
    server->Options(".*", [](const httplib::Request&, httplib::Response& res) {
        res.status = 200;
    });
}

void HTTPServer::handleReservation(const httplib::Request& req, httplib::Response& res) {
    total_requests++;
    
    try {
        auto request_json = json::parse(req.body);
        ReservationRequest reservation_req = request_json;
        
        // Trimite task în thread pool și obține future
        auto future = thread_pool->enqueue([this, reservation_req]() {
            return reservation_manager->createReservation(reservation_req);
        });
        
        // Așteaptă rezultatul
        auto response = future.get();
        
        if (response.success) {
            successful_requests++;
        }
        
        json response_json = response;
        res.set_content(response_json.dump(), "application/json");
        res.status = response.success ? 200 : 400;
        
    } catch (const std::exception& e) {
        json error_response = {
            {"success", false},
            {"message", std::string("Eroare: ") + e.what()}
        };
        res.set_content(error_response.dump(), "application/json");
        res.status = 500;
    }
}

void HTTPServer::handlePayment(const httplib::Request& req, httplib::Response& res) {
    total_requests++;
    
    try {
        auto request_json = json::parse(req.body);
        PaymentRequest payment_req = request_json;
        
        auto future = thread_pool->enqueue([this, payment_req]() {
            return reservation_manager->processPayment(payment_req);
        });
        
        auto response = future.get();
        
        if (response.success) {
            successful_requests++;
        }
        
        json response_json = response;
        res.set_content(response_json.dump(), "application/json");
        res.status = response.success ? 200 : 400;
        
    } catch (const std::exception& e) {
        json error_response = {
            {"success", false},
            {"message", std::string("Eroare: ") + e.what()}
        };
        res.set_content(error_response.dump(), "application/json");
        res.status = 500;
    }
}

void HTTPServer::handleCancellation(const httplib::Request& req, httplib::Response& res) {
    total_requests++;
    
    try {
        auto request_json = json::parse(req.body);
        CancellationRequest cancel_req = request_json;
        
        auto future = thread_pool->enqueue([this, cancel_req]() {
            return reservation_manager->cancelReservation(cancel_req);
        });
        
        auto response = future.get();
        
        if (response.success) {
            successful_requests++;
        }
        
        json response_json = response;
        res.set_content(response_json.dump(), "application/json");
        res.status = response.success ? 200 : 400;
        
    } catch (const std::exception& e) {
        json error_response = {
            {"success", false},
            {"message", std::string("Eroare: ") + e.what()}
        };
        res.set_content(error_response.dump(), "application/json");
        res.status = 500;
    }
}

void HTTPServer::handleStatus(const httplib::Request&, httplib::Response& res) {
    json status = {
        {"status", "running"},
        {"total_requests", total_requests.load()},
        {"successful_requests", successful_requests.load()},
        {"total_reservations", reservation_manager->getTotalReservations()},
        {"paid_reservations", reservation_manager->getPaidReservations()},
        {"active_tasks", thread_pool->active_tasks()}
    };
    
    res.set_content(status.dump(), "application/json");
    res.status = 200;
}

void HTTPServer::start() {
    std::cout << "[HTTPServer] Starting server on port " << port << "..." << std::endl;
    server->listen("0.0.0.0", port);
}

void HTTPServer::stop() {
    std::cout << "[HTTPServer] Stopping server..." << std::endl;
    server->stop();
}