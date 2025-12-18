#include "ridex.h"

/* =========================================================
   DRIVER SEARCH (FIXES undefined reference ERROR)
   ========================================================= */
int find_driver_by_phone(const char *phone, Driver *out) {
    FILE *f = fopen(DRIVERS_DAT, "rb");
    if (!f) return 0;

    Driver d;
    while (fread(&d, sizeof(Driver), 1, f) == 1) {
        if (strcmp(d.phone, phone) == 0) {
            if (out) *out = d;
            fclose(f);
            return 1;
        }
    }
    fclose(f);
    return 0;
}

/* =========================================================
   DRIVER FILE OPERATIONS
   ========================================================= */
void append_driver(const Driver *d) {
    FILE *f = fopen(DRIVERS_DAT, "ab");
    if (f) {
        fwrite(d, sizeof(Driver), 1, f);
        fclose(f);
    }
}

void append_driver_txt(const Driver *d) {
    FILE *t = fopen(DRIVERS_TXT, "a");
    if (t) {
        fprintf(t, "%d|%s|%s|%s\n",
                d->driver_id, d->name, d->phone, d->status);
        fclose(t);
    }
}

void rewrite_all_drivers() {
    FILE *f = fopen(DRIVERS_DAT, "rb");
    FILE *t = fopen(DRIVERS_TXT, "w");
    if (!f || !t) {
        if (f) fclose(f);
        if (t) fclose(t);
        return;
    }

    Driver d;
    while (fread(&d, sizeof(Driver), 1, f) == 1) {
        fprintf(t, "%d|%s|%s|%s\n",
                d.driver_id, d.name, d.phone, d.status);
    }
    fclose(f);
    fclose(t);
}

void delete_driver_by_id(int id) {
    FILE *f = fopen(DRIVERS_DAT, "rb");
    if (!f) return;

    FILE *tmp = fopen("drivers_tmp.dat", "wb");
    Driver d;

    while (fread(&d, sizeof(Driver), 1, f) == 1) {
        if (d.driver_id != id)
            fwrite(&d, sizeof(Driver), 1, tmp);
    }

    fclose(f);
    fclose(tmp);

    remove(DRIVERS_DAT);
    rename("drivers_tmp.dat", DRIVERS_DAT);

    rewrite_all_drivers();
}

/* =========================================================
   PAYMENT OPERATIONS
   ========================================================= */
void append_payment(const Payment *p) {
    FILE *f = fopen(PAYMENTS_DAT, "ab");
    if (f) {
        fwrite(p, sizeof(Payment), 1, f);
        fclose(f);
    }
}

void append_payment_txt(const Payment *p) {
    FILE *t = fopen(PAYMENTS_TXT, "a");
    if (t) {
        fprintf(t, "%d|%d|%d|%.2f|%ld\n",
                p->payment_id, p->ride_id,
                p->driver_id, p->amount, p->paid_at);
        fclose(t);
    }
}

void show_payments_for_driver(int driver_id) {
    FILE *f = fopen(PAYMENTS_DAT, "rb");
    if (!f) {
        printf("No payments found.\n");
        return;
    }

    Payment p;
    int found = 0;
    while (fread(&p, sizeof(Payment), 1, f) == 1) {
        if (p.driver_id == driver_id) {
            printf("Payment %d | Ride %d | ₹%.2f | %s",
                   p.payment_id, p.ride_id,
                   p.amount, ctime(&p.paid_at));
            found = 1;
        }
    }
    fclose(f);

    if (!found)
        printf("No payments for this driver.\n");
}

/* =========================================================
   GRAPH + DIJKSTRA (FARE CALCULATION)
   ========================================================= */
#include <float.h>

int load_locations_build_graph(char loc_names[][MAX_LOC_NAME],
                               int *loc_count,
                               float graph[][100],
                               int max_nodes) {
    *loc_count = 0;
    for (int i = 0; i < max_nodes; i++)
        for (int j = 0; j < max_nodes; j++)
            graph[i][j] = -1;

    FILE *f = fopen(LOCATIONS_TXT, "r");
    if (!f) return 0;

    char a[MAX_LOC_NAME], b[MAX_LOC_NAME];
    float d;

    while (fscanf(f, "%s %s %f", a, b, &d) == 3) {
        int ia = -1, ib = -1;

        for (int i = 0; i < *loc_count; i++) {
            if (strcmp(loc_names[i], a) == 0) ia = i;
            if (strcmp(loc_names[i], b) == 0) ib = i;
        }

        if (ia == -1) {
            strcpy(loc_names[*loc_count], a);
            ia = (*loc_count)++;
        }
        if (ib == -1) {
            strcpy(loc_names[*loc_count], b);
            ib = (*loc_count)++;
        }

        graph[ia][ib] = d;
        graph[ib][ia] = d;
    }
    fclose(f);
    return 1;
}

float run_dijkstra_and_get_distance(char loc_names[][MAX_LOC_NAME],
                                    int loc_count,
                                    float graph[][100],
                                    int src,
                                    int dst) {
    float dist[100];
    int visited[100] = {0};

    for (int i = 0; i < loc_count; i++)
        dist[i] = FLT_MAX;

    dist[src] = 0;

    for (int c = 0; c < loc_count; c++) {
        int u = -1;
        float min = FLT_MAX;

        for (int i = 0; i < loc_count; i++) {
            if (!visited[i] && dist[i] < min) {
                min = dist[i];
                u = i;
            }
        }

        if (u == -1) break;
        visited[u] = 1;

        for (int v = 0; v < loc_count; v++) {
            if (graph[u][v] >= 0 &&
                dist[v] > dist[u] + graph[u][v]) {
                dist[v] = dist[u] + graph[u][v];
            }
        }
    }

    if (dist[dst] == FLT_MAX) return -1;
    return dist[dst];
}

/* =========================================================
   SORTING (ADMIN ANALYTICS)
   ========================================================= */
void rides_load_all(RideArray *ra) {
    ra->arr = NULL;
    ra->n = 0;

    FILE *f = fopen(RIDES_DAT, "rb");
    if (!f) return;

    fseek(f, 0, SEEK_END);
    long size = ftell(f);
    rewind(f);

    ra->n = size / sizeof(Ride);
    ra->arr = malloc(sizeof(Ride) * ra->n);
    fread(ra->arr, sizeof(Ride), ra->n, f);

    fclose(f);
}

void rides_free(RideArray *ra) {
    if (ra->arr) free(ra->arr);
    ra->arr = NULL;
    ra->n = 0;
}

static int partition(Ride *a, int low, int high) {
    float pivot = a[high].fare;
    int i = low - 1;

    for (int j = low; j < high; j++) {
        if (a[j].fare <= pivot) {
            i++;
            Ride t = a[i];
            a[i] = a[j];
            a[j] = t;
        }
    }

    Ride t = a[i + 1];
    a[i + 1] = a[high];
    a[high] = t;

    return i + 1;
}

void quick_sort_rides_by_fare(Ride *a, int low, int high) {
    if (low < high) {
        int pi = partition(a, low, high);
        quick_sort_rides_by_fare(a, low, pi - 1);
        quick_sort_rides_by_fare(a, pi + 1, high);
    }
}

/* =========================================================
   MISSING FUNCTION IMPLEMENTATIONS
   ========================================================= */

/* Find driver by ID */
int find_driver_by_id(int id, Driver *out) {
    FILE *f = fopen(DRIVERS_DAT, "rb");
    if (!f) return 0;

    Driver d;
    while (fread(&d, sizeof(Driver), 1, f) == 1) {
        if (d.driver_id == id) {
            if (out) *out = d;
            fclose(f);
            return 1;
        }
    }
    fclose(f);
    return 0;
}

/* Show all rides */
void show_all_rides() {
    FILE *f = fopen(RIDES_DAT, "rb");
    if (!f) {
        printf("No rides found.\n");
        return;
    }

    Ride r;
    int found = 0;
    while (fread(&r, sizeof(Ride), 1, f) == 1) {
        printf("Ride %d | User %d | Driver %d | %s -> %s | Fare %.2f | Status %s\n",
               r.ride_id, r.user_id, r.driver_id,
               r.pickup, r.dropoff, r.fare, r.status);
        found = 1;
    }
    fclose(f);

    if (!found)
        printf("No rides found.\n");
}

/* Show all payments */
void show_all_payments() {
    FILE *f = fopen(PAYMENTS_DAT, "rb");
    if (!f) {
        printf("\033[1;33m💳 No payments found.\033[0m\n");
        return;
    }

    Payment p;
    int found = 0;
    printf("\033[1;36m┌──────────────────────────────────────────────────────────────────────┐\n");
    printf("│                        💳 PAYMENT RECORDS 💳                        │\n");
    printf("├──────────────────────────────────────────────────────────────────────┤\n\033[0m");
    
    while (fread(&p, sizeof(Payment), 1, f) == 1) {
        printf("💵 Payment %d | Ride %d | Driver %d | ₹%.2f\n",
               p.payment_id, p.ride_id, p.driver_id, p.amount);
        found = 1;
    }
    fclose(f);

    if (!found)
        printf("\033[1;33m💳 No payments found.\033[0m\n");
    else
        printf("\033[1;36m└──────────────────────────────────────────────────────────────────────┘\033[0m\n");
}

/* Get index by location name */
int get_index_by_name(char loc_names[][MAX_LOC_NAME], int loc_count, const char *name) {
    for (int i = 0; i < loc_count; i++) {
        if (strcmp(loc_names[i], name) == 0) {
            return i;
        }
    }
    return -1;
}

/* Location file operations */
int add_route_to_locations_file(const char *a, const char *b, float d) {
    FILE *f = fopen(LOCATIONS_TXT, "a");
    if (!f) return 0;
    
    fprintf(f, "%s %s %.2f\n", a, b, d);
    fclose(f);
    return 1;
}

int add_location_to_locations_file(const char *name) {
    // Location is implicitly added when routes are created
    // This is a placeholder implementation
    return 1;
}

int delete_route_from_locations_file(const char *a, const char *b) {
    FILE *f = fopen(LOCATIONS_TXT, "r");
    if (!f) return 0;
    
    FILE *tmp = fopen("locations_tmp.txt", "w");
    if (!tmp) {
        fclose(f);
        return 0;
    }
    
    char line_a[MAX_LOC_NAME], line_b[MAX_LOC_NAME];
    float dist;
    
    while (fscanf(f, "%s %s %f", line_a, line_b, &dist) == 3) {
        if (!((strcmp(line_a, a) == 0 && strcmp(line_b, b) == 0) ||
              (strcmp(line_a, b) == 0 && strcmp(line_b, a) == 0))) {
            fprintf(tmp, "%s %s %.2f\n", line_a, line_b, dist);
        }
    }
    
    fclose(f);
    fclose(tmp);
    
    remove(LOCATIONS_TXT);
    rename("locations_tmp.txt", LOCATIONS_TXT);
    return 1;
}

int delete_location_from_locations_file(const char *name) {
    FILE *f = fopen(LOCATIONS_TXT, "r");
    if (!f) return 0;
    
    FILE *tmp = fopen("locations_tmp.txt", "w");
    if (!tmp) {
        fclose(f);
        return 0;
    }
    
    char line_a[MAX_LOC_NAME], line_b[MAX_LOC_NAME];
    float dist;
    
    while (fscanf(f, "%s %s %f", line_a, line_b, &dist) == 3) {
        if (strcmp(line_a, name) != 0 && strcmp(line_b, name) != 0) {
            fprintf(tmp, "%s %s %.2f\n", line_a, line_b, dist);
        }
    }
    
    fclose(f);
    fclose(tmp);
    
    remove(LOCATIONS_TXT);
    rename("locations_tmp.txt", LOCATIONS_TXT);
    return 1;
}

/* Merge sort implementation */
static void merge(Ride *a, int left, int mid, int right) {
    int n1 = mid - left + 1;
    int n2 = right - mid;
    
    Ride *L = malloc(n1 * sizeof(Ride));
    Ride *R = malloc(n2 * sizeof(Ride));
    
    for (int i = 0; i < n1; i++)
        L[i] = a[left + i];
    for (int j = 0; j < n2; j++)
        R[j] = a[mid + 1 + j];
    
    int i = 0, j = 0, k = left;
    
    while (i < n1 && j < n2) {
        if (L[i].fare <= R[j].fare) {
            a[k] = L[i];
            i++;
        } else {
            a[k] = R[j];
            j++;
        }
        k++;
    }
    
    while (i < n1) {
        a[k] = L[i];
        i++;
        k++;
    }
    
    while (j < n2) {
        a[k] = R[j];
        j++;
        k++;
    }
    
    free(L);
    free(R);
}

static void merge_sort_helper(Ride *a, int left, int right) {
    if (left < right) {
        int mid = left + (right - left) / 2;
        
        merge_sort_helper(a, left, mid);
        merge_sort_helper(a, mid + 1, right);
        
        merge(a, left, mid, right);
    }
}

void merge_sort_rides_by_fare(Ride *a, int n) {
    if (n > 1) {
        merge_sort_helper(a, 0, n - 1);
    }
}

/* =========================================================
   SMART DRIVER ASSIGNMENT (DIJKSTRA-BASED)
   ========================================================= */
int find_nearest_available_driver(const char *pickup_location) {
    char loc_names[100][MAX_LOC_NAME];
    float graph[100][100];
    int loc_count = 0;
    
    if (!load_locations_build_graph(loc_names, &loc_count, graph, 100)) {
        return -1;
    }
    
    int pickup_idx = get_index_by_name(loc_names, loc_count, pickup_location);
    if (pickup_idx == -1) return -1;
    
    FILE *f = fopen(DRIVERS_DAT, "rb");
    if (!f) return -1;
    
    Driver d;
    int best_driver = -1;
    float min_distance = FLT_MAX;
    
    /* Assume drivers are at random locations for demo */
    char driver_locations[][MAX_LOC_NAME] = {
        "Reva", "Kattigenahalli", "Bagalur", "Yelahanka", "Hebbal"
    };
    int driver_idx = 0;
    
    while (fread(&d, sizeof(Driver), 1, f) == 1) {
        if (strcmp(d.status, "free") == 0) {
            int driver_loc_idx = get_index_by_name(loc_names, loc_count, 
                                                  driver_locations[driver_idx % 5]);
            if (driver_loc_idx != -1) {
                float dist = run_dijkstra_and_get_distance(loc_names, loc_count, 
                                                          graph, driver_loc_idx, pickup_idx);
                if (dist >= 0 && dist < min_distance) {
                    min_distance = dist;
                    best_driver = d.driver_id;
                }
            }
        }
        driver_idx++;
    }
    fclose(f);
    
    return best_driver;
}

void auto_assign_driver_to_ride(int ride_id) {
    Ride r;
    if (!load_ride_by_id(ride_id, &r)) return;
    
    int driver_id = find_nearest_available_driver(r.pickup);
    if (driver_id != -1) {
        r.driver_id = driver_id;
        strcpy(r.status, "assigned");
        update_ride_record(&r);
        
        /* Update driver status to busy */
        Driver d;
        if (find_driver_by_id(driver_id, &d)) {
            strcpy(d.status, "busy");
            /* Update driver in file - simplified for demo */
        }
        
        printf("\n[SUCCESS] Driver %d automatically assigned!\n", driver_id);
    }
}
