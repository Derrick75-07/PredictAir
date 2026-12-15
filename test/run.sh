#!/bin/bash
# Builds the firmware for a PC with simulated hardware and runs test scenarios.
# Usage: ./run.sh            (all scenarios)
#        ./run.sh demo kettle
cd "$(dirname "$0")"
mkdir -p build out
python3 build.py ../firmware/PredictAir build/sim.cpp || exit 1
g++ -std=c++17 -O1 -Wno-format -Imock -Ibuild build/sim.cpp -o build/sim || exit 1
ALL="boot no_oled demo demo_learning demo_stop rising_pm kettle empty_alert pm_unplug pm_garbage pm_fault pm_fan_recovers pm_fan_flaky pm_fan_flicker no_pm no_dht long_press bounce slow_drift no_wifi upload_fail wrap"
for s in ${@:-$ALL}; do echo "== $s"; ./build/sim "$s"; done
