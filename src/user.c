#include "ridex.h"

/* Local helpers declared static to avoid symbol clashes */
static int next_user_id_cached = 0;

/* UI helpers (reuse) */
extern void clear_screen();
extern void show_header(const char *title);

/* get next user id by scanning users.dat */
int get_next_user_id() {
    if (next_user_id_cached > 0) { next_user_id_cached++; return next_user_id_cached; }
    FILE *f = fopen(USERS_DAT,"rb");
    int maxid = 0;
    if (!f) {
        next_user_id_cached = USER_START_ID;
        return next_user_id_cached++;
    }
    User u;
    while (fread(&u,sizeof(User),1,f)==1) if (u.user_id > maxid) maxid = u.user_id;
    fclose(f);
    if (maxid < USER_START_ID - 1) maxid = USER_START_ID - 1;
    next_user_id_cached = maxid + 1;
    return next_user_id_cached++;
}

/* append user to dat and txt for admin readability */
void append_user(const User *u) {
    FILE *f = fopen(USERS_DAT,"ab");
    if (f) { fwrite(u,sizeof(User),1,f); fclose(f); }
    append_user_txt(u);
}
void append_user_txt(const User *u) {
    FILE *t = fopen(USERS_TXT,"a");
    if (t) {
        fprintf(t, "%d|%s|%s|%s\n", u->user_id, u->name, u->phone, u->email);
        fclose(t);
    }
}

/* find user by email/password */
int find_user_by_email_pass(const char *email, const char *pass, User *out) {
    FILE *f = fopen(USERS_DAT,"rb");
    if (!f) return 0;
    User u;
    while (fread(&u,sizeof(User),1,f)==1) {
        if (strcmp(u.email,email)==0 && strcmp(u.password,pass)==0) {
            if (out) *out = u;
            fclose(f);
            return 1;
        }
    }
    fclose(f);
    return 0;
}
int find_user_by_id_pass(int id, const char *pass, User *out) {
    FILE *f = fopen(USERS_DAT,"rb");
    if (!f) return 0;
    User u;
    while (fread(&u,sizeof(User),1,f)==1) {
        if (u.user_id == id && strcmp(u.password,pass)==0) {
            if (out) *out = u;
            fclose(f);
            return 1;
        }
    }
    fclose(f);
    return 0;
}

/* booking helpers: rides and graph/dijkstra prototypes are in header */
extern int load_locations_build_graph(char loc_names[][MAX_LOC_NAME], int *loc_count, float graph[][100], int max_nodes);
extern float run_dijkstra_and_get_distance(char loc_names[][MAX_LOC_NAME], int loc_count, float graph[][100], int src_idx, int dst_idx);

/* ride file helpers prototypes */
extern int get_next_ride_id();
extern void append_ride(const Ride *r);
extern void append_ride_txt(const Ride *r);
extern int load_ride_by_id(int rid, Ride *out);
extern void update_ride_record(const Ride *r);
extern int queue_enqueue(int ride_id);

/* UI */
void user_register() {
    show_header("USER REGISTRATION");
    User u; memset(&u,0,sizeof(u));
    u.user_id = get_next_user_id();
    printf("Name: "); fgets(u.name, MAX_NAME, stdin); u.name[strcspn(u.name,"\n")] = 0;
    printf("Phone: "); fgets(u.phone, MAX_PHONE, stdin); u.phone[strcspn(u.phone,"\n")] = 0;
    printf("Email: "); fgets(u.email, MAX_EMAIL, stdin); u.email[strcspn(u.email,"\n")] = 0;
    printf("Password: "); fgets(u.password, 32, stdin); u.password[strcspn(u.password,"\n")] = 0;

    append_user(&u);
    /* update in-memory hash table */
    extern void ht_insert(int key);
    ht_insert(u.user_id);

    printf("\n[SUCCESS] Registration completed!\n");
    printf("Your User ID: %d\n", u.user_id);
    printf("\nPress Enter to continue...");
    getchar();
}

/* helper to get next ride id */
int get_next_ride_id() {
    FILE *f = fopen(RIDES_DAT,"rb");
    int maxid = 0;
    if (!f) return 1;
    Ride r;
    while (fread(&r,sizeof(Ride),1,f)==1) if (r.ride_id > maxid) maxid = r.ride_id;
    fclose(f);
    return maxid + 1;
}

void append_ride(const Ride *r) {
    FILE *f = fopen(RIDES_DAT,"ab"); if (f) { fwrite(r,sizeof(Ride),1,f); fclose(f); }
    append_ride_txt(r);
}
void append_ride_txt(const Ride *r) {
    FILE *t = fopen(RIDES_TXT,"a");
    if (t) {
        fprintf(t, "%d|%d|%d|%s|%s|%.2f|%.2f|%s|%ld|%ld\n", r->ride_id, r->user_id, r->driver_id, r->pickup, r->dropoff, r->distance_km, r->fare, r->status, r->requested_at, r->completed_at);
        fclose(t);
    }
}

/* Load ride by id */
int load_ride_by_id(int rid, Ride *out) {
    FILE *f = fopen(RIDES_DAT,"rb");
    if (!f) return 0;
    Ride r;
    while (fread(&r,sizeof(Ride),1,f)==1) {
        if (r.ride_id == rid) { if (out) *out = r; fclose(f); return 1; }
    }
    fclose(f); return 0;
}

/* Update ride record in dat and txt (rewrite txt fully) */
void update_ride_record(const Ride *r) {
    /* update binary file */
    FILE *f = fopen(RIDES_DAT,"rb+");
    if (f) {
        Ride tmp; while (fread(&tmp,sizeof(Ride),1,f)==1) {
            if (tmp.ride_id == r->ride_id) {
                fseek(f, - (long)sizeof(Ride), SEEK_CUR);
                fwrite(r, sizeof(Ride), 1, f);
                break;
            }
        }
        fclose(f);
    }
    /* rewrite rides.txt completely from dat for sync */
    FILE *fin = fopen(RIDES_DAT,"rb");
    FILE *tout = fopen(RIDES_TXT,"w");
    if (fin && tout) {
        Ride x;
        while (fread(&x,sizeof(Ride),1,fin)==1) {
            fprintf(tout,"%d|%d|%d|%s|%s|%.2f|%.2f|%s|%ld|%ld\n", x.ride_id, x.user_id, x.driver_id, x.pickup, x.dropoff, x.distance_km, x.fare, x.status, x.requested_at, x.completed_at);
        }
    }
    if (fin) fclose(fin);
    if (tout) fclose(tout);
}

/* User menu functions */
void book_ride_for_user(const User *u) {
    show_header("BOOK A RIDE");
    /* load graph */
    char names[100][MAX_LOC_NAME];
    float graph[100][100];
    int loc_count = 0;
    if (!load_locations_build_graph(names, &loc_count, graph, 100)) {
        printf("No locations configured. Contact admin.\n");
        return;
    }
    printf("Available Locations Near REVA University:\n\n");
    printf("+----------------------------------------------+\n");
    for (int i=0;i<loc_count;i++) {
        printf("| %d. %-39s |\n", i+1, names[i]);
    }
    printf("+----------------------------------------------+\n\n");

    int pick_idx = -1, drop_idx = -1;
    int tries = 3;
    while (tries--) {
        printf("Enter pickup number: ");
        if (scanf("%d%*c",&pick_idx)!=1) { while(getchar()!='\n'); pick_idx = -1; }
        printf("Enter drop number: ");
        if (scanf("%d%*c",&drop_idx)!=1) { while(getchar()!='\n'); drop_idx = -1; }
        if (pick_idx<1 || pick_idx>loc_count || drop_idx<1 || drop_idx>loc_count) {
            printf("Invalid choice. Attempts left %d\n", tries);
            continue;
        }
        if (pick_idx == drop_idx) {
            if (tries>0) { printf("Pickup and drop cannot be same. Attempts left %d\n", tries); continue; }
            else { printf("Too many invalid attempts. Cancelling booking.\n"); return; }
        }
        break;
    }
    int src = pick_idx-1, dst = drop_idx-1;
    float dist = run_dijkstra_and_get_distance(names, loc_count, graph, src, dst);
    if (dist < 0) { printf("No route found between locations.\n"); return; }
    float fare = 30.0 + dist * 8.0; /* base + per km */
    Ride r; memset(&r,0,sizeof(r));
    r.ride_id = get_next_ride_id();
    r.user_id = u->user_id;
    r.driver_id = 0;
    strncpy(r.pickup, names[src], MAX_LOC_NAME-1);
    strncpy(r.dropoff, names[dst], MAX_LOC_NAME-1);
    r.distance_km = dist;
    r.fare = fare;
    strcpy(r.status, "requested");
    r.requested_at = time(NULL);
    r.completed_at = 0;

    append_ride(&r);
    if (!queue_enqueue(r.ride_id)) {
        printf("[ERROR] Queue full, ride stored but not queued.\n");
    } else {
        printf("\n[SUCCESS] Ride booked successfully!\n");
        printf("\n+----------------------------------------------+\n");
        printf("|              BOOKING CONFIRMATION            |\n");
        printf("+----------------------------------------------+\n");
        printf("| Ride ID: %-33d |\n", r.ride_id);
        printf("| Route: %s -> %-25s |\n", names[src], names[dst]);
        printf("| Distance: %.2f km %-27s |\n", dist, "");
        printf("| Fare: Rs.%.2f %-30s |\n", fare, "");
        printf("+----------------------------------------------+\n");
        
        printf("\n");
        auto_assign_driver_to_ride(r.ride_id);
    }
    printf("\nPress Enter to continue...");
    getchar();
}

void cancel_ride_for_user() {
    show_header("CANCEL RIDE");
    int rid; 
    printf("Enter Ride ID to cancel: "); 
    if (scanf("%d%*c",&rid)!=1){
        printf("\n[ERROR] Invalid input\n");
        while(getchar()!='\n'); 
        printf("\nPress Enter to continue...");
        getchar();
        return;
    }
    
    Ride r;
    if (!load_ride_by_id(rid,&r)) { 
        printf("\n[ERROR] Ride not found.\n"); 
        printf("\nPress Enter to continue...");
        getchar();
        return; 
    }
    
    if (strcmp(r.status,"completed")==0 || strcmp(r.status,"cancelled")==0) { 
        printf("\n[ERROR] Cannot cancel completed/cancelled ride.\n"); 
        printf("\nPress Enter to continue...");
        getchar();
        return; 
    }
    
    strcpy(r.status,"cancelled");
    r.completed_at = time(NULL);
    update_ride_record(&r);
    printf("\n[SUCCESS] Ride %d cancelled.\n", rid);
    printf("\nPress Enter to continue...");
    getchar();
}

void view_my_rides(int uid) {
    show_header("MY RIDE HISTORY");
    show_rides_for_user(uid);
}

/* show rides filter by user */
void show_rides_for_user(int user_id) {
    FILE *f = fopen(RIDES_DAT,"rb");
    if (!f) { 
        printf("No rides recorded.\n"); 
        printf("\nPress Enter to continue...");
        getchar();
        return; 
    }
    
    printf("Your Ride History:\n");
    printf("Ride ID | Driver ID | Route           | Fare   | Status\n");
    printf("--------+-----------+-----------------+--------+--------\n");
    
    Ride r; int found=0;
    while (fread(&r,sizeof(Ride),1,f)==1) {
        if (r.user_id == user_id) {
            found = 1;
            printf("%-7d | %-9d | %s -> %s | %-6.2f | %s\n", 
                   r.ride_id, r.driver_id, r.pickup, r.dropoff, r.fare, r.status);
        }
    }
    fclose(f);
    
    if (!found) printf("No rides found.\n");
    
    printf("\nPress Enter to continue...");
    getchar();
}

/* the user login and menu */
void user_menu_loop(User u) {
    int ch;
    while (1) {
        show_header("USER DASHBOARD");
        printf("Welcome %s (User ID: %d)\n\n", u.name, u.user_id);
        printf("+----------------------------------------------+\n");
        printf("|  [1] Book New Ride                          |\n");
        printf("|  [2] Cancel Existing Ride                   |\n");
        printf("|  [3] View My Ride History                    |\n");
        printf("|  [4] Logout                                  |\n");
        printf("+----------------------------------------------+\n\n");
        printf("Choose option (1-4): ");
        
        if (scanf("%d%*c",&ch)!=1) { 
            printf("\n[ERROR] Invalid input!\n");
            while(getchar()!='\n'); 
            continue; 
        }
        
        if (ch==1) book_ride_for_user(&u);
        else if (ch==2) cancel_ride_for_user();
        else if (ch==3) view_my_rides(u.user_id);
        else if (ch==4) {
            printf("\n[SUCCESS] Logged out successfully!\n");
            break;
        } else {
            printf("\n[ERROR] Invalid choice! Please select 1-4.\n");
        }
    }
}

/* login interface */
void user_login() {
    show_header("USER LOGIN");
    int attempts = 3;
    while (attempts--) {
        int id; char pass[32];
        printf("User ID: "); 
        if (scanf("%d%*c",&id)!=1){
            printf("\n[ERROR] Invalid User ID\n");
            while(getchar()!='\n'); 
            continue;
        }
        printf("Password: "); 
        fgets(pass,32,stdin); 
        pass[strcspn(pass,"\n")] = 0;
        
        User u; 
        if (find_user_by_id_pass(id, pass, &u)) { 
            user_menu_loop(u); 
            return; 
        } else {
            printf("\n[ERROR] Invalid credentials. Attempts left: %d\n", attempts);
            if (attempts > 0) {
                printf("\nPress Enter to try again...");
                getchar();
            }
        }
    }
    printf("\n[ERROR] Too many failed attempts, returning to main menu.\n");
    printf("\nPress Enter to continue...");
    getchar();
}
