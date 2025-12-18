#ifndef RIDEX_H
#define RIDEX_H

/* Common includes */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

/* ===== Constants ===== */
#define USER_START_ID 1
#define DRIVER_START_ID 1000

#define USERS_DAT "data/users.dat"
#define USERS_TXT "data/users.txt"
#define DRIVERS_DAT "data/drivers.dat"
#define DRIVERS_TXT "data/drivers.txt"
#define RIDES_DAT "data/rides.dat"
#define RIDES_TXT "data/rides.txt"
#define PAYMENTS_DAT "data/payments.dat"
#define PAYMENTS_TXT "data/payments.txt"
#define LOCATIONS_TXT "data/locations.txt"

#define MAX_NAME 64
#define MAX_PHONE 20
#define MAX_EMAIL 80
#define MAX_LOC_NAME 64
#define MAX_STATUS 20

/* ===== Structs ===== */
typedef struct {
    int user_id;
    char name[MAX_NAME];
    char phone[MAX_PHONE];
    char email[MAX_EMAIL];
    char password[32];
} User;

typedef struct {
    int driver_id;
    char name[MAX_NAME];
    char phone[MAX_PHONE];
    char status[16]; /* "free" or "busy" */
} Driver;

typedef struct {
    int ride_id;
    int user_id;
    int driver_id; /* 0 if not assigned */
    char pickup[MAX_LOC_NAME];
    char dropoff[MAX_LOC_NAME];
    float distance_km;
    float fare;
    char status[MAX_STATUS]; /* requested / accepted / completed / cancelled */
    time_t requested_at;
    time_t completed_at;
} Ride;

typedef struct {
    int payment_id;
    int ride_id;
    int driver_id;
    float amount;
    time_t paid_at;
} Payment;

/* Linked list node for driver finance (in-memory convenience) */
typedef struct FinanceNode {
    int ride_id;
    int driver_id;
    float amount;
    struct FinanceNode *next;
} FinanceNode;

/* ===== Prototypes: UI utils ===== */
void clear_screen();
void show_header(const char *title);
void loading(const char *msg);

/* ===== Prototypes: file I/O helpers ===== */
int get_next_user_id();
int get_next_driver_id();
int get_next_ride_id();
int get_next_payment_id();

void append_user(const User *u);
void append_user_txt(const User *u);
int find_user_by_email_pass(const char *email, const char *pass, User *out);
int find_user_by_id_pass(int id, const char *pass, User *out);

void append_driver(const Driver *d);
void append_driver_txt(const Driver *d);
int find_driver_by_phone(const char *phone, Driver *out);
int find_driver_by_id(int id, Driver *out);
void rewrite_all_drivers(); /* rewrite drivers.txt from dat when changes */
void delete_driver_by_id(int id);

void append_ride(const Ride *r);
void append_ride_txt(const Ride *r);
int load_ride_by_id(int rid, Ride *out);
void update_ride_record(const Ride *r);
void show_rides_for_user(int user_id);
void show_all_rides();

void append_payment(const Payment *p);
void append_payment_txt(const Payment *p);
void show_payments_for_driver(int driver_id);
void show_all_payments();

/* ===== Prototypes: locations / graph / dijkstra ===== */
int load_locations_build_graph(char loc_names[][MAX_LOC_NAME], int *loc_count, float graph[][100], int max_nodes);
int add_route_to_locations_file(const char *a, const char *b, float d);
int add_location_to_locations_file(const char *name);
int delete_route_from_locations_file(const char *a, const char *b);
int delete_location_from_locations_file(const char *name);

/* Dijkstra */
int get_index_by_name(char loc_names[][MAX_LOC_NAME], int loc_count, const char *name);
float run_dijkstra_and_get_distance(char loc_names[][MAX_LOC_NAME], int loc_count, float graph[][100], int src_idx, int dst_idx);

/* ===== Prototypes: DS structures (integrated logic) ===== */
/* Simple hash table for id presence (small, in-memory) */
void ht_init();
void ht_insert(int key);
int ht_exists(int key);

/* Circular queue for ride requests (stores ride_ids) */
void queue_init();
int queue_enqueue(int ride_id);
int queue_dequeue(int *out_ride_id);
int queue_peek(int *out_ride_id);
int queue_size();

/* Linked list finance management */
void finance_init();
void finance_add(int ride_id, int driver_id, float amount);
void finance_show_for_driver(int driver_id);

/* Merge sort for rides (used in admin analytics) */
typedef struct RideArray {
    Ride *arr;
    int n;
} RideArray;
void rides_load_all(RideArray *ra);
void rides_free(RideArray *ra);
void merge_sort_rides_by_fare(Ride *a, int n);
void quick_sort_rides_by_fare(Ride *a, int low, int high);

/* Smart driver assignment */
int find_nearest_available_driver(const char *pickup_location);
void auto_assign_driver_to_ride(int ride_id);

/* ===== Prototypes: modules ===== */
/* user.c */
void user_register();
void user_login();

/* driver.c */
void driver_login();

/* admin.c */
int admin_login();
void admin_menu();

/* main.c has main() */

#endif /* RIDEX_H */
