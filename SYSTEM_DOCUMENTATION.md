# RideX - Data Storage & Data Structure Implementation

## 🎯 WHAT DATA IS STORED WHERE

### 1. **BINARY FILES (.dat)** - Fast Storage for Program Use

#### users.dat
```
What's stored: User account records
Structure: Each record = 1 User struct
  ├─ user_id (int)
  ├─ name (char[64])
  ├─ phone (char[20])
  ├─ email (char[80])
  └─ password (char[32])

When used: 
  • User login authentication
  • Find user by email/password
  • Search operations
  
Performance: O(n) scan but fast binary I/O
```

#### drivers.dat
```
What's stored: Driver account records
Structure: Each record = 1 Driver struct
  ├─ driver_id (int)
  ├─ name (char[64])
  ├─ phone (char[20])
  └─ status (char[16]) - "free" or "busy"

When used:
  • Driver login (by phone)
  • Find driver by ID
  • Update driver status
  
Performance: Fast binary search by ID or phone
```

#### rides.dat
```
What's stored: All ride booking records
Structure: Each record = 1 Ride struct
  ├─ ride_id (int)
  ├─ user_id (int)
  ├─ driver_id (int) - 0 if not assigned
  ├─ pickup (char[64])
  ├─ dropoff (char[64])
  ├─ distance_km (float)
  ├─ fare (float)
  ├─ status (char[20]) - "requested"/"accepted"/"completed"
  ├─ requested_at (time_t)
  └─ completed_at (time_t)

When used:
  • Store ride bookings
  • Update ride status
  • Track ride history
  
Performance: Fast binary writes, sequential reads
```

#### payments.dat
```
What's stored: Payment transaction records
Structure: Each record = 1 Payment struct
  ├─ payment_id (int)
  ├─ ride_id (int)
  ├─ driver_id (int)
  ├─ amount (float)
  └─ paid_at (time_t)

When used:
  • Record driver earnings
  • Track payments
  • Generate payment reports
  
Performance: Fast binary append
```

---

### 2. **TEXT FILES (.txt)** - Human-Readable Sync & Audit Trail

#### users.txt
```
Format: ID|Name|Phone|Email
Example:
1|John Doe|9999999999|john@email.com
2|Jane Smith|8888888888|jane@email.com

Purpose:
  • Admin can read without parsing binary
  • Audit trail (who registered)
  • Data verification
  
How it syncs:
  User registers → append_user() writes to .dat
                → append_user_txt() writes to .txt
                → Both files updated simultaneously ✅
```

#### drivers.txt
```
Format: ID|Name|Phone|Status
Example:
1000|Rajesh Kumar|9876543210|free
1001|Suresh Babu|9876543211|busy

Purpose:
  • Admin roster view
  • Status tracking
  • Easy data verification
  
How it syncs:
  Add driver → append_driver() writes to .dat
            → append_driver_txt() writes to .txt ✅
  
  Delete driver → delete_driver_by_id() removes from .dat
               → rewrite_all_drivers() regenerates .txt ✅
```

#### rides.txt
```
Format: RideID|UserID|DriverID|Pickup|Dropoff|Distance|Fare|Status
Example:
1|1|0|Downtown|Airport|15.5|465.00|requested
2|2|1000|Hotel|Station|8.2|246.00|completed

Purpose:
  • Ride history audit trail
  • Admin reporting
  • Data transparency
  
How it syncs:
  Book ride → append_ride() writes to .dat
           → append_ride_txt() writes to .txt ✅
  
  Accept ride → update_ride_record() updates .dat
             → rewrite_all_rides() regenerates .txt ✅
```

#### payments.txt
```
Format: PaymentID|RideID|DriverID|Amount|Timestamp
Example:
1|1|1000|465.00|1702923456
2|2|1001|246.00|1702923457

Purpose:
  • Payment ledger
  • Finance audit
  • Driver earnings verification
  
How it syncs:
  Complete ride → append_payment() writes to .dat
               → append_payment_txt() writes to .txt ✅
```

#### locations.txt
```
Format: LocationA LocationB Distance_KM
Example:
Downtown Airport 15.5
Downtown Hotel 5.3
Hotel Station 8.2
Airport Station 22.1

Purpose:
  • Graph for Dijkstra algorithm
  • Fare calculation network
  • Route management
  
How it updates:
  Add route → add_route_to_locations_file() appends line
  
  Delete route → delete_route_from_locations_file() rewrites file
```

---

## 🔄 HOW FILE SYNCHRONIZATION WORKS

### The Sync Pattern (For Every Operation)

**Pattern: Binary File ← Main Storage | Text File ← Mirror for Audit**

```c
void append_user(const User *u) {
    // STEP 1: Write to binary (main storage)
    FILE *f = fopen(USERS_DAT, "ab");
    if (f) {
        fwrite(u, sizeof(User), 1, f);  // Binary write
        fclose(f);
    }
    
    // STEP 2: Auto-sync to text (audit trail)
    append_user_txt(u);  // Automatically called!
}

void append_user_txt(const User *u) {
    // Text file stays in sync
    FILE *t = fopen(USERS_TXT, "a");
    if (t) {
        fprintf(t, "%d|%s|%s|%s\n", 
                u->user_id, u->name, u->phone, u->email);
        fclose(t);
    }
}
```

**Result:**
- ✅ Binary file: Fast, compact (for program)
- ✅ Text file: Human-readable (for admin)
- ✅ Both always in sync!

---

## 📊 DATA STRUCTURES - WHAT ROLE EACH PLAYS

### 1. **HASH TABLE** - ID Presence Tracking (In-Memory)

```c
static int HT[10007];  // Simple hash table

void ht_init() {
    memset(HT, 0, sizeof(HT));
}

void ht_insert(int key) {
    int idx = key % 10007;
    HT[idx] = 1;  // Mark as present
}

int ht_exists(int key) {
    return HT[key % 10007];  // O(1) lookup!
}
```

**What it stores:**
- User IDs (1, 2, 3, etc.)
- Driver IDs (1000, 1001, 1002, etc.)

**How it works:**
1. When system starts: `load_ids_into_hashtable()` scans all .dat files
2. Inserts every existing ID into hash table
3. When new user registers: `ht_insert(user_id)` adds to table

**Role:**
- ✅ Quick ID validation (O(1) instead of O(n))
- ✅ Prevent duplicate IDs
- ✅ Fast existence check

**Example:**
```
User 5 tries to register
  ├─ Check: ht_exists(5)?
  ├─ If 0 → New user, allow registration
  ├─ Register → ht_insert(5) now marks as used
  └─ If 1 → Already exists, reject
```

---

### 2. **CIRCULAR QUEUE** - Ride Request Management (In-Memory)

```c
static int Q[500];        // Queue buffer
static int QF=0, QR=0, QC=0;  // Front, Rear, Count

void queue_init() { 
    QF = QR = QC = 0; 
}

int queue_enqueue(int ride_id) {
    if (QC >= 500) return 0;  // Full
    Q[QR] = ride_id;
    QR = (QR + 1) % 500;      // Circular
    QC++;
    return 1;
}

int queue_dequeue(int *out) {
    if (QC == 0) return 0;    // Empty
    *out = Q[QF];
    QF = (QF + 1) % 500;      // Circular
    QC--;
    return 1;
}
```

**What it stores:**
- Ride IDs waiting for driver assignment

**How it works:**
```
User books ride (ID=5)
  └─ queue_enqueue(5)     [Add to rear]
     Queue: [5]

User books ride (ID=6)
  └─ queue_enqueue(6)     [Add to rear]
     Queue: [5, 6]

Driver accepts next ride
  └─ queue_dequeue(&rid)  [Get from front, remove]
     Returns: 5
     Queue: [6]
```

**Role:**
- ✅ FIFO management (first booked = first assigned)
- ✅ Driver gets oldest pending ride
- ✅ Fair distribution

**Example Queue Operation:**
```
Initial:   Queue = [empty]
Book 1:    Queue = [1]
Book 2:    Queue = [1, 2]
Book 3:    Queue = [1, 2, 3]
Driver 1 accepts: Queue = [2, 3] (took ride 1)
Driver 2 accepts: Queue = [3] (took ride 2)
```

---

### 3. **LINKED LIST** - Driver Earnings Tracking (In-Memory)

```c
typedef struct FinanceNode {
    int ride_id;
    int driver_id;
    float amount;
    struct FinanceNode *next;
} FinanceNode;

static FinanceNode *finance_head = NULL;

void finance_add(int ride_id, int driver_id, float amount) {
    FinanceNode *n = malloc(sizeof(FinanceNode));
    n->ride_id = ride_id;
    n->driver_id = driver_id;
    n->amount = amount;
    n->next = finance_head;
    finance_head = n;  // Insert at head (O(1))
}

void finance_show_for_driver(int driver_id) {
    FinanceNode *p = finance_head;
    while (p) {
        if (p->driver_id == driver_id) {
            printf("Ride %d | Amount %.2f\n", 
                   p->ride_id, p->amount);
        }
        p = p->next;
    }
}
```

**What it stores:**
- All payments made to drivers (current session)
- ride_id → amount mapping per driver

**How it works:**
```
Driver 1000 completes ride 5
  └─ Create payment (ride=5, driver=1000, amount=465)
     └─ finance_add(5, 1000, 465)
        └─ Insert at head of linked list

Driver 1000 completes ride 7
  └─ Create payment (ride=7, driver=1000, amount=350)
     └─ finance_add(7, 1000, 350)
        └─ Insert at head (push before previous)

List structure:
    Node: ride=7, driver=1000, amount=350
      ↓
    Node: ride=5, driver=1000, amount=465
      ↓
    NULL

When driver views earnings:
  └─ finance_show_for_driver(1000)
     └─ Traverse list, print all driver's rides
```

**Role:**
- ✅ Track driver earnings (current session)
- ✅ Fast insertion (O(1) at head)
- ✅ Complete payment history

**Why Linked List?**
- Fast insertion (push to head = O(1))
- No size limits (unlike array)
- Easy traversal for all driver's payments

---

### 4. **GRAPH** - Location Network for Route Finding (File + Memory)

```c
// In memory: 2D adjacency matrix
float graph[100][100];  // Distance between locations
char loc_names[100][MAX_LOC_NAME];  // Location names
int loc_count = 0;

// Read from locations.txt and build graph
int load_locations_build_graph(...) {
    FILE *f = fopen(LOCATIONS_TXT, "r");
    
    char a[MAX_LOC_NAME], b[MAX_LOC_NAME];
    float d;
    
    // locations.txt: "Downtown Airport 15.5"
    while (fscanf(f, "%s %s %f", a, b, &d) == 3) {
        // Find/add locations to list
        int ia = get_location_index(a, ...);  // Or add new
        int ib = get_location_index(b, ...);  // Or add new
        
        // Create bidirectional edges
        graph[ia][ib] = d;
        graph[ib][ia] = d;
    }
    fclose(f);
    return 1;
}
```

**What it stores:**
```
Locations (nodes):
  ├─ Downtown (index 0)
  ├─ Airport (index 1)
  ├─ Hotel (index 2)
  └─ Station (index 3)

Routes (edges with distances):
  Downtown ↔ Airport (15.5 km)
  Downtown ↔ Hotel (5.3 km)
  Hotel ↔ Station (8.2 km)
  Airport ↔ Station (22.1 km)

Graph representation (adjacency matrix):
              Downtown  Airport  Hotel  Station
     Downtown    0      15.5    5.3     ∞
     Airport    15.5     0      ∞      22.1
     Hotel      5.3      ∞      0      8.2
     Station     ∞      22.1    8.2     0
```

**How it works:**
```
locations.txt contains:
Downtown Airport 15.5
Downtown Hotel 5.3
Hotel Station 8.2
Airport Station 22.1

When ride is booked:
  User: Downtown → Station
  load_locations_build_graph() builds graph
  
  Dijkstra algorithm finds shortest path:
  Path 1: Downtown→Airport→Station = 15.5 + 22.1 = 37.6 km
  Path 2: Downtown→Hotel→Station = 5.3 + 8.2 = 13.5 km ✓ SHORTEST!
  
  Distance: 13.5 km
  Fare = 13.5 × $35/km = $472.50
```

**Role:**
- ✅ Store location network
- ✅ Calculate shortest path (Dijkstra)
- ✅ Fair fare calculation based on actual route
- ✅ Route management (add/delete routes)

**Why Graph?**
- Represents road network perfectly
- Dijkstra finds optimal route
- Supports complex networks with multiple paths

---

## 🔗 HOW IT ALL CONNECTS

### Data Flow Diagram

```
┌─────────────────────────────────────────────────────────┐
│                   USER OPERATIONS                        │
└────────────┬────────────────────────────────────────────┘
             │
             ├─────────────────────────────────────────────┐
             │                                             │
       ┌─────▼────────┐                        ┌──────────▼──┐
       │ USER REGISTER│                        │BOOK A RIDE  │
       └─────┬────────┘                        └──────────┬──┘
             │                                           │
             ├─► ht_insert(user_id)                      │
             │   [Hash Table]                            │
             │                                           │
             ├─► append_user()                           │
             │   ├─ Write to users.dat                   │
             │   └─ append_user_txt() → users.txt        │
             │                                           │
             │                          ┌────────────────┘
             │                          │
             │                   ┌──────▼─────────────┐
             │                   │ LOAD LOCATION GRAPH│
             │                   └──────┬─────────────┘
             │                          │
             │                    ┌─────▼──────────┐
             │                    │ READ locations.txt
             │                    │ BUILD graph[100][100]
             │                    └─────┬──────────┘
             │                          │
             │                    ┌─────▼──────────┐
             │                    │ DIJKSTRA ALGORITHM
             │                    │ Find shortest path
             │                    │ Calculate fare
             │                    └─────┬──────────┘
             │                          │
             │                  ┌───────▼────────────┐
             │                  │ append_ride()
             │                  │ ├─ Write to rides.dat
             │                  │ └─ rides.txt (synced)
             │                  └───────┬────────────┘
             │                          │
             │                   ┌──────▼────────┐
             │                   │ queue_enqueue(ride_id)
             │                   │ [Queue] Add to requests
             │                   └──────┬────────┘
             │                          │
             └──────────────────────────┴──────────────────┐
                                                           │
┌──────────────────────────────────────────────────────────▼──┐
│              DRIVER OPERATIONS                              │
└──────────────────────────────────────────────────────────┬──┘
                                                           │
                                      ┌────────────────────┘
                                      │
                              ┌───────▼───────────┐
                              │ DRIVER ACCEPTS RIDE│
                              └───────┬───────────┘
                                      │
                              ┌───────▼───────────────┐
                              │ queue_dequeue(&ride_id)
                              │ [Queue] Get oldest ride
                              └───────┬───────────────┘
                                      │
                              ┌───────▼────────────┐
                              │ update_ride_record()
                              │ ├─ Update rides.dat
                              │ └─ rides.txt (synced)
                              └───────┬────────────┘
                                      │
                       ┌──────────────┴──────────────┐
                       │                             │
                ┌──────▼───────┐         ┌──────────▼──┐
                │COMPLETE RIDE │         │  PAYMENT    │
                └──────┬───────┘         └──────────┬──┘
                       │                            │
                ┌──────▼────────────────┐          │
                │ update_ride_record()   │          │
                │ ├─ Update rides.dat    │          │
                │ └─ rides.txt (synced)  │          │
                └──────┬────────────────┘           │
                       │                            │
                ┌──────▼─────────────────┐          │
                │ append_payment()        │◄─────────┘
                │ ├─ Write to payments.dat
                │ └─ payments.txt (synced)
                └──────┬─────────────────┘
                       │
                ┌──────▼──────────────────┐
                │ finance_add()            │
                │ [Linked List] Store $$  │
                └──────┬──────────────────┘
                       │
                       ├─► finance_show_for_driver()
                       │   Display earnings from list
                       │
                       └─► show_payments_for_driver()
                           Read from payments.dat
```

---

## 📋 COMPLETE DATA FLOW EXAMPLE

### Scenario: User Books Ride, Driver Completes It

```
STEP 1: USER REGISTERS
────────────────────────
Input: name, phone, email, password
  ├─ Hash Table: ht_insert(user_id) → Track ID
  ├─ Binary: users.dat ← Store user struct
  └─ Text: users.txt ← "1|John|9999|john@mail.com"
  
  Files: ✅ users.dat + users.txt SYNCED

STEP 2: USER BOOKS RIDE
───────────────────────
Input: pickup="Downtown", dropoff="Station"
  ├─ Graph: Load locations.txt, build graph[100][100]
  ├─ Algorithm: Run Dijkstra(Downtown, Station)
  │   └─ Find: Downtown→Hotel→Station = 13.5 km
  ├─ Calculation: Fare = 13.5 × $35 = $472.50
  ├─ Binary: rides.dat ← Store ride struct
  ├─ Text: rides.txt ← "1|1|0|Downtown|Station|13.5|472.50|requested"
  └─ Queue: queue_enqueue(1) ← Add to driver queue
  
  Files: ✅ rides.dat + rides.txt SYNCED
  Queue: ✅ Ride 1 waiting for driver

STEP 3: DRIVER ACCEPTS RIDE
────────────────────────────
Driver 1000 checks pending:
  ├─ Queue: queue_peek(&ride_id) → Returns 1
  │  Display: "Ride 1: Downtown→Station, $472.50"
  └─ Driver selects "Accept"
  
Action:
  ├─ Queue: queue_dequeue(&ride_id) → Removes ride from queue
  ├─ Update ride: driver_id=1000, status="accepted"
  ├─ Binary: rides.dat ← Update record
  └─ Text: rides.txt ← Regenerate with new status
  
  Files: ✅ rides.dat + rides.txt SYNCED

STEP 4: DRIVER COMPLETES RIDE
──────────────────────────────
Driver arrives at station:
  ├─ Update ride: status="completed", timestamp
  ├─ Binary: rides.dat ← Update record
  └─ Text: rides.txt ← Regenerate with new status
  
Create payment:
  ├─ Generate: payment_id, ride_id, driver_id, amount, timestamp
  ├─ Binary: payments.dat ← Store payment struct
  ├─ Text: payments.txt ← "1|1|1000|472.50|1702923456"
  └─ Linked List: finance_add(1, 1000, 472.50) ← In-memory earnings
  
  Files: ✅ rides.dat + rides.txt SYNCED
  Files: ✅ payments.dat + payments.txt SYNCED
  Memory: ✅ Earnings in linked list

STEP 5: DRIVER VIEWS EARNINGS
──────────────────────────────
Driver selects "View Earnings":
  ├─ Linked List: finance_show_for_driver(1000)
  │  └─ Display: "Ride 1 | $472.50"
  └─ File: show_payments_for_driver(1000)
     └─ Display all payments from payments.dat
     
Both show same amount! ✅
```

---

## ✅ SYNCHRONIZATION SUMMARY

### Automatic File Sync Pattern

**When ADD operation occurs:**
```
append_user() {
    fwrite to users.dat
    append_user_txt()  ← AUTO CALLS
}
Result: Both .dat and .txt updated ✅
```

**When UPDATE operation occurs:**
```
update_ride_record() {
    Rewrite rides.dat with updated record
    rewrite_all_rides()  ← AUTO CALLS
}
Result: rides.txt regenerated from .dat ✅
```

**When DELETE operation occurs:**
```
delete_driver_by_id() {
    Remove from drivers.dat
    rewrite_all_drivers()  ← AUTO CALLS
}
Result: drivers.txt regenerated from .dat ✅
```

**NO MANUAL SYNC NEEDED!**

---

## 🎯 KEY TAKEAWAYS

| Component | What it stores | Purpose | Performance |
|-----------|----------------|---------|-------------|
| **Hash Table** | User/Driver IDs | ID validation | O(1) |
| **Queue** | Ride IDs | Fair ride assignment (FIFO) | O(1) |
| **Linked List** | Payment records | Driver earnings (current session) | O(1) insert |
| **Graph** | Location network | Dijkstra route calculation | O(n²) search |
| **Binary Files** | Raw data structs | Fast program storage | Binary I/O |
| **Text Files** | Human-readable | Admin audit trail | Readable format |

---

## 🔗 HOW DATA STRUCTURES WORK TOGETHER

1. **Hash Table** validates IDs don't duplicate
2. **Queue** ensures fair ride assignment (FIFO)
3. **Graph** calculates optimal routes and fares
4. **Linked List** tracks driver earnings in session
5. **Binary Files** store everything permanently
6. **Text Files** provide human-readable backup & audit

**All synced automatically on every operation!** ✅