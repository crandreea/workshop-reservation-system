# Tehnical Report
## 1. Introduction
The goal of this project is to implement a **concurent client-server system** for managing reservations for workshops offered by cultural centers, with a focus on:
- concurrent execution using a thread pool
- asynchronous operations using future/promise
- correct synchronization to ensure data consistency
- periodic integrity verification

## 2. Architecture and design Decisions
### 2.1. Thread Pool
- Based on `std::thread`, `std::queue` and `std::condition_variable`
- Generic `enqueue` method supporting arbitrary tasks
- Returns `std::future` for asynchronous results

**Advantages:**
- Limits the number of active threads (prevents overhead)
- Thread reuse reduces latency
- Queue allows buffering during peak load

### 2.2. Reservation Manager
**Responsibilities:**
- CRUD operations for reservations
- Capacity and availability checks
- Financial transaction handling
- Periodic consistency checks

**Synchronization:**
```
std::shared_mutex rw_mutex;

// Multiple concurrent reads
std::shared_lock lock(rw_mutex);

// Exclusive write
std::unique_lock lock(rw_mutex);
```

### 2.3. HTTP Server
Library: `cpp-httplib`
**Endpoints:**
- `POST /api/reserve` – Create reservation
- `POST /api/payment` – Process payment
- `POST /api/cancel` – Cancel reservation
- `GET /api/status` – Server statistics

**Request handling:**
Each HTTP request is dispatched to the thread pool for asynchronous execution.

### 2.4. Periodic Checker
**Functionality:**
- Marks expired reservations (>15s without payment)
- Validates consistency between reservations and transactions
- Detects capacity overlaps
- Generates a detailed report

**Rationale:**
The checker must observe a consistent system state without concurrent modifications.

## 3. Communication Protocol
Format: HTTP REST + JSON
Example Request / Response:
```
// Request
POST /api/reserve
{
  "name": "Ion Popescu",
  "cnp": "1234567890123",
  "center_id": 1,
  "workshop_id": 2,
  "time": "14:00"
}

// Response
{
  "success": true,
  "reservation_id": 42,
  "message": "Reservation successful...",
  "amount": 150.0
}
```
## 4. Persistence
Format: Text files with `|` delimiter
Example (`reservation.txt`):
> 1|Ion Popescu|1234567890123|1|2|14:00|1|1735740000<br>
2|Maria Ionescu|9876543210987|2|3|15:30|0|1735740120

## 5. Concurrency Implementation
**Advantages of using `Future/Promise`:**
- Client waits without busy-waiting
- Clean decoupling between producer and consumer
- Supports exception propagation

**Avoided Race Conditions:**
**Problem 1: Overbooking**
```
std::unique_lock lock(rw_mutex);
if (isAvailable()) {
    createReservation();
}
```
**Problem 2: Inconsistent periodic verification**
```
std::unique_lock lock(rw_mutex);
```
**Problem 3: Timeout race**
```
std::unique_lock lock(rw_mutex);
if (reservation.status == PENDING && expired()) {
    reservation.status = EXPIRED;
}
```
## 6. Testing Scenarios
## 7. Conclusion