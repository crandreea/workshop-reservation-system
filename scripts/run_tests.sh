#!/bin/bash

# Script pentru rularea testelor cu 20 clienți timp de 120 secunde
# Usage: ./run_test.sh [check_interval]
# check_interval: 5 sau 10 (secunde)

CHECK_INTERVAL=${1:-10}
NUM_CLIENTS=20
DURATION=120
SERVER_PORT=8080

echo "=========================================="
echo "Workshop Reservation System - Load Test"
echo "=========================================="
echo "Number of clients: $NUM_CLIENTS"
echo "Test duration: $DURATION seconds"
echo "Periodic check interval: ${CHECK_INTERVAL}s"
echo "=========================================="
echo ""

# Verifică dacă serverul rulează
if ! nc -z localhost $SERVER_PORT 2>/dev/null; then
    echo "ERROR: Server is not running on port $SERVER_PORT"
    echo "Please start the server first with:"
    echo "  ./build/server/workshop_server $CHECK_INTERVAL"
    exit 1
fi

echo "Server detected on port $SERVER_PORT"
echo "Starting $NUM_CLIENTS clients..."
echo ""

# Array pentru a ține track de PID-urile clienților
CLIENT_PIDS=""

# Pornește clienții în background
for i in $(seq 1 $NUM_CLIENTS); do
    ./build/client/workshop_client $i $DURATION 127.0.0.1 $SERVER_PORT> "data/logs/client_${i}.log" 2>&1 &
    pid=$!
    CLIENT_PIDS="$CLIENT_PIDS $pid"
    echo "Started client $i (PID: $pid)"
    sleep 0.1
done

echo ""
echo "All clients started. Waiting for test completion..."
echo "Progress:"

# Monitorizează progresul
START_TIME=$(date +%s)
while true; do
    CURRENT_TIME=$(date +%s)
    ELAPSED=$((CURRENT_TIME - START_TIME))
    
    if [ $ELAPSED -ge $DURATION ]; then
        break
    fi
    
    REMAINING=$((DURATION - ELAPSED))
    echo -ne "  Elapsed: ${ELAPSED}s / ${DURATION}s (${REMAINING}s remaining)\r"
    sleep 1
done

echo ""
echo ""
echo "Test duration completed. Waiting for clients to finish..."

# Așteaptă ca toți clienții să se termine
for pid in $CLIENT_PIDS; do
    wait "$pid" 2>/dev/null
done

echo ""
echo "=========================================="
echo "Test completed successfully!"
echo "=========================================="
echo ""
echo "Results location:"
echo "  - Client logs: data/logs/client_*.log"
echo "  - Verification report: data/logs/verification_${CHECK_INTERVAL}s.log"
echo "  - Reservations: data/reservations.txt"
echo "  - Transactions: data/transactions.txt"
echo ""
echo "To view the verification report:"
echo "  cat data/logs/verification_${CHECK_INTERVAL}s.log"
echo ""
echo "To get server statistics:"
echo "  curl http://localhost:$SERVER_PORT/api/status"
echo ""