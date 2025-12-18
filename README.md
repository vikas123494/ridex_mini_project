# RideX - Professional Cab Booking System

## 📁 Project Structure

```
CBP/
├── src/           # Source Code Files
│   ├── main.c     # Main program entry point
│   ├── user.c     # User registration, login, booking
│   ├── driver.c   # Driver login, ride management
│   ├── admin.c    # Admin panel, analytics
│   ├── helpers.c  # Core algorithms & file operations
│   └── ridex.h    # Header file with all declarations
├── bin/           # Executable Files
│   └── ridex_organized.exe  # Main executable
├── data/          # Data Storage Files
│   ├── users.dat/txt        # User records
│   ├── drivers.dat/txt      # Driver records
│   ├── rides.dat/txt        # Ride bookings
│   ├── payments.dat/txt     # Payment transactions
│   └── locations.txt        # Location network
└── run_ridex_organized.bat  # Easy launcher
```

## 🚀 How to Run

**Method 1:** Double-click `run_ridex_organized.bat`
**Method 2:** Run `bin\ridex_organized.exe` from command prompt

## 🔑 Login Credentials

### User Login (ID + Password)
- Register new users through option 1
- Login with User ID and password

### Driver Login (Phone Number)
- 9876543210 (Rajesh Kumar)
- 9876543211 (Suresh Babu)  
- 9876543212 (Mahesh Reddy)
- 9876543213 (Ganesh Rao)
- 9876543214 (Ramesh Singh)

### Admin Login
- Username: admin
- Password: admin123

## 🎯 Key Features

✅ **Data Structures & Algorithms:**
- Graph + Dijkstra's Algorithm (shortest path)
- Circular Queue (ride request management)
- Hash Table (fast ID lookup)
- Linked List (driver earnings)
- Quick Sort & Merge Sort (analytics)

✅ **Professional Features:**
- Smart driver assignment based on proximity
- Real-time fare calculation
- Complete booking workflow
- Payment processing
- Admin analytics and management

✅ **File Management:**
- Binary files (.dat) for fast access
- Text files (.txt) for human readability
- Automatic synchronization between formats

## 🛠️ Compilation

```bash
gcc -o bin\ridex_organized src\main.c src\user.c src\driver.c src\admin.c src\helpers.c
```

## 📊 Academic Project Requirements

- ✅ Menu-driven interface
- ✅ Multiple data structures implementation
- ✅ File handling (binary + text)
- ✅ Algorithm implementation (Dijkstra, sorting)
- ✅ Modular programming approach
- ✅ Professional code organization