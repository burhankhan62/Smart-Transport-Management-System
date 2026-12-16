#!/usr/bin/env sh
set -eu
cd "$(dirname "$0")"
g++ -std=c++11 -O2 -Wall -Wextra -Wpedantic src/main.cpp src/graph.cpp src/system.cpp -o smart_transport
exec ./smart_transport "$@"
