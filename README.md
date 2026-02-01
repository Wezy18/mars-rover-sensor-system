# Mars Rover Sensor System (MEDA Simulation)

This repository contains a modular C program that simulates collecting and analyzing environmental sensor data from a Mars rover, inspired by systems like NASA’s MEDA (Mars Environmental Dynamics Analyzer).

The project focuses on safe input handling, structured data processing, and clear reporting of environmental conditions that could impact rover operations. It was built to practice low-level programming concepts, modular design, and defensive coding techniques in C.

## About the Project

This program simulates a rover collecting multiple environmental readings and evaluating whether conditions are safe for continued operation.

For each reading, the system:
- collects sensor data from user input
- validates values against defined physical limits
- performs calculations and aggregates
- evaluates warning and shutdown conditions
- outputs formatted results to the console
- writes data to a file and verifies it by reading it back

The project emphasizes clarity, reliability, and safety - all important considerations in embedded systems and mission-critical software.

## Features

- Structured sensor data collection using C structs
- Robust input validation for all numeric values
- Configurable number of sensor readings
- Calculation of:
  - average temperature
  - average windspeed
  - Dust Severity Index (DSI)
- Automated warning detection for unsafe conditions
- Clear, formatted console output
- Secure file writing and read-back verification
- Modular design using separate source and header files

## Sensor Data Collected

Each reading includes:
- Label (short identifier)
- Temperature (°C)
- Windspeed (m/s)
- Dust level (%)
- Radiation level (mSv/h)

## Dust Severity Index (DSI)

To better represent environmental risk, the program calculates a Dust Severity Index using a simple model that increases dust impact when winds are stronger:

```text
DSI = dust_level × (1 + windspeed / 100)
```

This allows dust conditions to scale realistically based on atmospheric activity.

## Warning & Status Logic

The system checks for unsafe conditions across all readings:

- High temperature
- Excessive windspeed
- Elevated dust levels or DSI
- Elevated radiation levels

Based on these checks, the rover is classified as:

- OPERATIONAL
- OPERATIONAL WITH CAUTION (dust mitigation recommended)
- SHUTDOWN REQUIRED (critical temperature or radiation detected)

## Project Structure

```
project-root/
├── rover_main.c // Program entry point and orchestration
├── rover_functions.c // Input handling, calculations, warnings, file I/O
├── rover_module.h // Constants, structs, and function prototypes
├── sensor_data.txt // Generated output file
└── README.md
```

## How to Build & Run

### Compile

Using GCC or Clang:

```bash
gcc -Wall -Wextra -std=c11 -o rover rover_main.c rover_functions.c
```

### Run

```bash
./rover
```

You will be prompted to enter a label and sensor values for each reading.

## File Output
After processing, results are written to sensor_data.txt in a readable, CSV-style format.

The program then reads the file back and prints it to the console to verify that data was written correctly.

## Configuration
Key values can be adjusted in the source files:

- Number of readings (NUM_READINGS)
- Warning thresholds (temperature, wind, dust, radiation)
- Output filename
- Maximum label length

This makes the system easy to extend or adapt to different scenarios.

## Purpose & Learning Goals
This project was built as part of my coursework and personal practice in systems-level programming. It demonstrates:

- Comfort working in C with dynamic memory
- Modular program organization
- Defensive programming and validation
- Clear reporting of computed results
- Attention to reliability and correctness

The design mirrors real-world concerns found in embedded systems, aerospace software, and safety-critical applications.

## Author

Rebecca Corder

October 1, 2025
