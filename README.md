# RideX - Professional Cab Booking System

RideX is a menu-driven cab booking system developed in C that simulates a real-world ride-booking workflow.

The project focuses on applying Data Structures, Algorithms, modular programming, and file handling to build a complete console-based transportation management system.

---

## Project Overview

RideX supports multiple types of users and provides a complete booking workflow including:

- User registration and login
- Driver management
- Ride booking
- Driver assignment
- Fare calculation
- Payment processing
- Admin analytics
- Persistent data storage

The project was designed to demonstrate how fundamental Data Structures and Algorithms can be applied to a practical software system.

---

## Key Features

### User Management

- User registration
- User login
- User profile management
- Ride booking
- Booking history

### Driver Management

- Driver login
- Driver availability
- Ride assignment
- Ride management
- Driver earnings tracking

### Ride Management

- Ride request handling
- Smart driver assignment
- Location-based driver selection
- Shortest-path calculation
- Fare calculation
- Ride status management

### Payment Management

- Payment processing
- Transaction storage
- Payment records

### Admin Panel

- Driver management
- User management
- Ride monitoring
- Payment analytics
- System statistics

---

## Data Structures & Algorithms

One of the main objectives of RideX was to implement core Data Structures and Algorithms in a practical application.

### Graph + Dijkstra's Algorithm

Used to determine the shortest path between locations in the ride network.

### Circular Queue

Used for managing incoming ride requests.

### Hash Table

Used for efficient ID-based lookups.

### Linked List

Used for maintaining driver earnings and related records.

### Sorting Algorithms

Implemented:

- Quick Sort
- Merge Sort

These are used for processing and organizing analytical data.

---

## System Architecture

```text
                    RideX
                      │
          ┌───────────┴───────────┐
          │                       │
        User                   Driver
          │                       │
          └───────────┬───────────┘
                      │
                Ride Booking
                      │
                      ▼
              Driver Assignment
                      │
                      ▼
              Route Calculation
                      │
                      ▼
               Fare Calculation
                      │
                      ▼
                 Payment
                      │
                      ▼
                Data Storage
                      │
                      ▼
                  Admin

CBP/
│
├── src/
│   ├── main.c          # Main program entry point
│   ├── user.c          # User registration, login and booking
│   ├── driver.c        # Driver login and ride management
│   ├── admin.c         # Admin panel and analytics
│   ├── helpers.c       # Core algorithms and file operations
│   └── ridex.h         # Shared declarations
│
├── bin/
│   └── ridex_organized.exe
│
├── data/
│   ├── users.dat
│   ├── users.txt
│   ├── drivers.dat
│   ├── drivers.txt
│   ├── rides.dat
│   ├── rides.txt
│   ├── payments.dat
│   ├── payments.txt
│   └── locations.txt
│
└── run_ridex_organized.bat
