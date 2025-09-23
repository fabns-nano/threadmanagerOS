#!/usr/bin/env bash

set -euo pipefail

SRC="../tests/grpc_server.cpp"
OUT="../tests/grpc_server"
LOG="../tests/grpc_server.log"

# Kompilieren
g++ -std=c++17 -pthread \
    -I../protobuf \
    -I/usr/include \
    ../tests/grpc_server.cpp \
    ../protobuf/tests/command.pb.cc \
    ../protobuf/tests/command.grpc.pb.cc \
    -lgrpc++ -lprotobuf -o "$OUT"

echo "[*] Starte gRPC-Server im Hintergrund. Log: $LOG"
# Server im Hintergrund starten und Log schreiben
"$OUT" > "$LOG" 2>&1 &

echo "[*] Server läuft mit PID $!"