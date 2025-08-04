# Embedded Pong Game for NXP MKL25Z

## Overview
This project implements the classic Pong game on a graphical LCD using an NXP/Freescale MKL25Z128 microcontroller. It demonstrates FreeRTOS-based multitasking and peripheral control.

## Features
- Multi-task architecture with FreeRTOS
- Left and right paddle control via GPIO buttons
- Ball movement and collision detection
- Graphical rendering on segment-based LCD
- UART output for debugging

## Requirements
- NXP/Freescale MKL25Z128 microcontroller (Kinetis L series)
- Eclipse IDE (MCU Expresso or CodeWarrior) with Processor Expert
- FreeRTOS kernel

## Build & Flash
1. Import the project into Eclipse/MCU Expresso.  
2. Configure Processor Expert settings if needed.  
3. Build the project to generate the ELF binary.  
4. Use a debug probe (e.g., J-Link) to flash the MKL25Z128.

## Usage
1. Power on the device; the game initializes automatically.  
2. Use the left and right buttons to move the paddles.  
3. Monitor game status and scores on the LCD.  
4. Open a serial terminal at 115200 baud for debug logs.

## License
This project is released under the MIT License. See LICENSE for details.
