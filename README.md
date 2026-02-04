# Workshop Reservation System

### Dependencies
- **C++17** or newer
- **CMake 3.15+**
- **pthread**

### External Libraries(Header-Only)
- [cpp-httplip](https://github.com/yhirose/cpp-httplib) - Server/Client HTTP
- [nlohmann/json](https://github.com/nlohmann/json) - JSON processing

## Instalation

1. Clone Dependencies
```
# Create folder for external libraries
mkdir -p external
cd external

# Download cpp-httplib
git clone https://github.com/yhirose/cpp-httplib.git

# Download nlohmann/json
git clone https://github.com/nlohmann/json.git

cd ..
```
2. Compile

```
# Create folder build
mkdir build
cd build

# Configure CMake
cmake ..

# Compile
make -j$(nproc)

# Generated:
# - build/server/workshop_server
# - build/client/workshop_client
```

## Usage

**Start Server**
```
# Din directorul root al proiectului
./build/server/workshop_server [check_interval]

# Exemple:
./build/server/workshop_server 5   # Verificare la 5 secunde
./build/server/workshop_server 10  # Verificare la 10 secunde (default)
```

**Server parameters**
- `check_interval`: interval for periodaical checking (5 or 10 seconds)
- Port: 8080 (hardcoded)
- Thread pool: 8 threads (hardcoded)
- Timeout payment: 15 seconds (hardcoded)

**Start Client Manually**
```
# Un singur client
./build/client/workshop_client [client_id] [duration] [host] [port]

# Exemple:
./build/client/workshop_client 1 120                    # Client ID=1, 120s
./build/client/workshop_client 2 120 http://localhost 8080
```

**Run Test for 20 clients**
```
# Fă scriptul executabil
chmod +x scripts/run_test.sh

# Rulează testul cu verificare la 10s
./scripts/run_test.sh 10

# Sau cu verificare la 5s
./scripts/run_test.sh 5
```

**Test scenario**
- 20 concurent clients
- test duration 120 seconds
- each client sends request every 2 seconds 
- ~1200 requests in total

## Endpoints API
1. Create Reservation

```
POST /api/reserve
Content-Type: application/json

{
  "name": "Ion Popescu",
  "cnp": "1234567890123",
  "center_id": 1,
  "workshop_id": 2,
  "time": "14:00"
}

Response 200:
{
  "success": true,
  "reservation_id": 42,
  "message": "Rezervare reușită...",
  "amount": 150.0
}
```

2. Payment

```
POST /api/payment
Content-Type: application/json

{
  "reservation_id": 42,
  "card_number": "1234567890123456",
  "cvv": "123"
}

Response 200:
{
  "success": true,
  "message": "Plată procesată cu succes",
  "transaction_id": 15
}
```

3. Cancel reservation
```
POST /api/cancel
Content-Type: application/json

{
  "reservation_id": 42,
  "cnp": "1234567890123"
}

Response 200:
{
  "success": true,
  "message": "Rezervare anulată cu succes",
  "refund_amount": 150.0
}
```

4. Server status
```
GET /api/status

Response 200:
{
  "status": "running",
  "total_requests": 1250,
  "successful_requests": 1100,
  "total_reservations": 450,
  "paid_reservations": 380,
  "active_tasks": 3
}
```