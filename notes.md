# CAN Terminal Logger
The purpose of this project is to learn the basics of CAN and how to capture CAN frames with timestamps

# setup.sh
These shell script allows a virtucal CAN (vcan0) to be set up to simulate a CAN bus without extra hardware

# SocketCAN.cpp
This file creates a raw CAN socket and listens for any CAN frames being transmitted on vcan0.

Once it receives CAN frames, it outputs the frame to a CSV file called "capture.csv".

The program will keep running until the user presses Ctrl+C, allowing for a clean shutdown using csigaction.

# capture.csv
The file generated to store CAN frames

# SocketCAN
Compiled using 'g++ -std=c++17 SocketCAN.cpp -o SocketCAN'

Will need to generate random CAN frames on vcan0 by running: 'cangen vcan0 -g 100'

Once CAN frames are sent onto vcan0, run by typing './SocketCAN'