#include "ridex.h"

/* UI & helpers in other files */
extern void show_header(const char *title);
extern void loading(const char *msg);
extern int load_locations_build_graph(char loc_names[][MAX_LOC_NAME], int *loc_count, float graph[][100], int max_nodes);
extern int add_route_to_locations_file(const char *a, const char *b, float d);
extern int add_location_to_locations_file(const char *name);
extern int delete_route_from_locations_file(const char *a, const char *b);
extern int delete_location_from_locations_file(const char *name);

/* file operation prototypes used */
extern void append_driver(const Driver *d);
extern void append_driver_txt(const Driver *d);
extern void rewrite_all_drivers();
extern void delete_driver_by_id(int id);
extern void show_all_rides();
extern void show_all_payments();
extern void show_payments_for_driver(int driver_id);

/* find next driver id */
int get_next_driver_id() {
    FILE *f = fopen(DRIVERS_DAT,"rb");
    int maxid = 0;
    if (!f) return DRIVER_START_ID;
    Driver d;
    while (fread(&d,sizeof(Driver),1,f)==1) if (d.driver_id > maxid) maxid = d.driver_id;
    fclose(f);
    if (maxid < DRIVER_START_ID - 1) maxid = DRIVER_START_ID - 1;
    return maxid + 1;
}

/* admin login */
int admin_login() {
    show_header("ADMIN LOGIN");
    char user[64], pass[64];
    printf("Username: "); fgets(user,64,stdin); user[strcspn(user,"\n")] = 0;
    printf("Password: "); fgets(pass,64,stdin); pass[strcspn(pass,"\n")] = 0;
    if (strcmp(user,"admin")==0 && strcmp(pass,"admin123")==0) { printf("Admin authenticated.\n"); return 1; }
    printf("Invalid admin credentials.\n");
    return 0;
}

/* manage drivers: append and rewrite */
void admin_add_driver() {
    show_header("ADD DRIVER");
    Driver d; memset(&d,0,sizeof(d));
    d.driver_id = get_next_driver_id();
    printf("Name: "); fgets(d.name,MAX_NAME,stdin); d.name[strcspn(d.name,"\n")] = 0;
    printf("Phone: "); fgets(d.phone,MAX_PHONE,stdin); d.phone[strcspn(d.phone,"\n")] = 0;
    strcpy(d.status,"free");
    append_driver(&d);
    append_driver_txt(&d);
    printf("\n[SUCCESS] Driver added with ID %d\n", d.driver_id);
    printf("\nPress Enter to continue...");
    getchar();
}

void admin_delete_driver_menu() {
    show_header("DELETE DRIVER");
    int id; 
    printf("Enter Driver ID to delete: "); 
    if (scanf("%d%*c",&id)!=1){
        printf("[ERROR] Invalid input\n");
        while(getchar()!='\n'); 
        printf("\nPress Enter to continue...");
        getchar();
        return;
    }
    delete_driver_by_id(id);
    printf("\n[SUCCESS] Driver deletion attempted (check drivers.txt)\n");
    printf("\nPress Enter to continue...");
    getchar();
}

/* Locations management */
void admin_add_location() {
    show_header("ADD LOCATION");
    char name[MAX_LOC_NAME]; 
    printf("Location name: "); 
    fgets(name,MAX_LOC_NAME,stdin); 
    name[strcspn(name,"\n")] = 0;
    
    if (add_location_to_locations_file(name)) 
        printf("\n[SUCCESS] Location added. Now add routes connecting it via 'Add Route'\n");
    else 
        printf("\n[ERROR] Failed to add location.\n");
    
    printf("\nPress Enter to continue...");
    getchar();
}
void admin_add_route() {
    show_header("ADD ROUTE");
    char a[MAX_LOC_NAME], b[MAX_LOC_NAME];
    float d;
    printf("From: "); fgets(a,MAX_LOC_NAME,stdin); a[strcspn(a,"\n")] = 0;
    printf("To: "); fgets(b,MAX_LOC_NAME,stdin); b[strcspn(b,"\n")] = 0;
    printf("Distance (km): "); 
    if (scanf("%f%*c",&d)!=1){
        printf("\n[ERROR] Invalid distance\n");
        while(getchar()!='\n'); 
        printf("\nPress Enter to continue...");
        getchar();
        return;
    }
    
    if (add_route_to_locations_file(a,b,d)) 
        printf("\n[SUCCESS] Route added.\n"); 
    else 
        printf("\n[ERROR] Failed to add route.\n");
    
    printf("\nPress Enter to continue...");
    getchar();
}
void admin_delete_route() {
    show_header("DELETE ROUTE");
    char a[MAX_LOC_NAME], b[MAX_LOC_NAME];
    printf("From: "); fgets(a,MAX_LOC_NAME,stdin); a[strcspn(a,"\n")] = 0;
    printf("To: "); fgets(b,MAX_LOC_NAME,stdin); b[strcspn(b,"\n")] = 0;
    if (delete_route_from_locations_file(a,b)) printf("Route removed.\n"); else printf("Failed.\n");
}
void admin_delete_location() {
    show_header("DELETE LOCATION");
    char name[MAX_LOC_NAME]; printf("Location name: "); fgets(name,MAX_LOC_NAME,stdin); name[strcspn(name,"\n")] = 0;
    if (delete_location_from_locations_file(name)) printf("Location removed and related routes deleted.\n"); else printf("Failed.\n");
}

/* View functions simple wrappers */
void admin_view_users() {
    show_header("ALL USERS");
    FILE *f = fopen(USERS_TXT,"r");
    if (!f) { 
        printf("No users found.\n"); 
        printf("\nPress Enter to continue...");
        getchar();
        return; 
    }
    
    printf("ID | Name | Phone | Email\n");
    printf("---+------+-------+-------\n");
    
    char line[256];
    while (fgets(line,256,f)) {
        printf("%s", line);
    }
    fclose(f);
    
    printf("\nPress Enter to continue...");
    getchar();
}
void admin_view_drivers() {
    show_header("ALL DRIVERS");
    FILE *f = fopen(DRIVERS_TXT,"r");
    if (!f) { 
        printf("No drivers found.\n"); 
        printf("\nPress Enter to continue...");
        getchar();
        return; 
    }
    
    printf("ID   | Name          | Phone      | Status\n");
    printf("-----+---------------+------------+-------\n");
    
    char line[256];
    while (fgets(line,256,f)) {
        printf("%s", line);
    }
    fclose(f);
    
    printf("\nPress Enter to continue...");
    getchar();
}
void admin_view_rides() {
    show_header("ALL RIDES");
    FILE *f = fopen(RIDES_TXT,"r");
    if (!f) { 
        printf("No rides found.\n"); 
        printf("\nPress Enter to continue...");
        getchar();
        return; 
    }
    
    printf("Ride ID | User ID | Driver ID | Pickup -> Dropoff | Fare | Status\n");
    printf("--------+---------+-----------+-------------------+------+--------\n");
    
    char line[512];
    while (fgets(line,512,f)) {
        printf("%s", line);
    }
    fclose(f);
    
    printf("\nPress Enter to continue...");
    getchar();
}
void admin_view_payments() {
    show_header("ALL PAYMENTS");
    FILE *f = fopen(PAYMENTS_TXT,"r");
    if (!f) { 
        printf("No payments found.\n"); 
        printf("\nPress Enter to continue...");
        getchar();
        return; 
    }
    
    printf("Payment ID | Ride ID | Driver ID | Amount | Timestamp\n");
    printf("-----------+---------+-----------+--------+-----------\n");
    
    char line[256];
    while (fgets(line,256,f)) {
        printf("%s", line);
    }
    fclose(f);
    
    printf("\nPress Enter to continue...");
    getchar();
}

/* Sorting: load all rides, allow sort by fare - merge sort will be used */
extern void rides_load_all(RideArray *ra);
extern void rides_free(RideArray *ra);
extern void merge_sort_rides_by_fare(Ride *a, int n);
extern void quick_sort_rides_by_fare(Ride *a, int low, int high);

void admin_sort_rides_menu() {
    show_header("SORT RIDES BY FARE");
    RideArray ra; rides_load_all(&ra);
    if (ra.n==0) { 
        printf("No rides found.\n"); 
        printf("\nPress Enter to continue...");
        getchar();
        return; 
    }
    
    int ch; 
    printf("1. Merge Sort by fare\n2. Quick Sort by fare\nChoose: "); 
    if (scanf("%d%*c",&ch)!=1){
        printf("\n[ERROR] Invalid choice\n");
        while(getchar()!='\n'); 
        printf("\nPress Enter to continue...");
        getchar();
        return;
    }
    
    if (ch==1) merge_sort_rides_by_fare(ra.arr, ra.n);
    else if (ch==2) quick_sort_rides_by_fare(ra.arr, 0, ra.n-1);
    else {
        printf("\n[ERROR] Invalid choice\n");
        rides_free(&ra);
        printf("\nPress Enter to continue...");
        getchar();
        return;
    }
    
    printf("\nSorted rides by fare:\n");
    printf("Ride ID | Fare   | Route           | Status\n");
    printf("--------+--------+-----------------+--------\n");
    
    for (int i=0;i<ra.n;i++) {
        Ride *r = &ra.arr[i];
        printf("%-7d | %-6.2f | %s -> %s | %s\n", 
               r->ride_id, r->fare, r->pickup, r->dropoff, r->status);
    }
    rides_free(&ra);
    
    printf("\nPress Enter to continue...");
    getchar();
}

void admin_menu() {
    int ch;
    while (1) {
        show_header("ADMIN PANEL");
        printf("1. Add Driver\n2. Delete Driver\n3. View Users\n4. View Drivers\n5. View Rides\n6. View Payments\n7. Manage Locations\n8. Sort Rides (analytics)\n9. Logout\n");
        printf("Choose: ");
        if (scanf("%d%*c",&ch)!=1){ while(getchar()!='\n'); continue; }
        if (ch==1) admin_add_driver();
        else if (ch==2) admin_delete_driver_menu();
        else if (ch==3) admin_view_users();
        else if (ch==4) admin_view_drivers();
        else if (ch==5) admin_view_rides();
        else if (ch==6) admin_view_payments();
        else if (ch==7) {
            int sub;
            printf("1.Add Location 2.Add Route 3.Delete Route 4.Delete Location\nChoose: "); if (scanf("%d%*c",&sub)!=1){while(getchar()!='\n'); continue;}
            if (sub==1) admin_add_location();
            else if (sub==2) admin_add_route();
            else if (sub==3) admin_delete_route();
            else if (sub==4) admin_delete_location();
        }
        else if (ch==8) admin_sort_rides_menu();
        else if (ch==9) break;
    }
}
