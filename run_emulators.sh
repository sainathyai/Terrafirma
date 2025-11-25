#!/bin/bash
cd "/mnt/c/Users/Sainatha Yatham/Documents/GauntletAI/Week5/TerraFirma/lidar_challenge"
./emulator/rover_emulator 1 --loop &
./emulator/rover_emulator 2 --loop &
./emulator/rover_emulator 3 --loop &
./emulator/rover_emulator 4 --loop &
./emulator/rover_emulator 5 --loop &
wait
