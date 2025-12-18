#include "ridex.h"
#include <unistd.h>

/* Small global in-memory DS */
static int HT[10007]; /* simple hash presence table (0/1) - used by ht_* */
static int Q[500];
static int QF=0, QR=0, QC=0;
static FinanceNode *finance_head = NULL;

/* Forward prototypes for module init */
void init_system();

void clear_screen() {
    // Simplified clear screen for better compatibility
    printf("\n\n\n");
}

void show_header(const char *title) {
    printf("\n\n");
    printf("================================================\n");
    printf("           RIDEX - CAB BOOKING SYSTEM          \n");
    printf("================================================\n");
    printf("              %s\n", title);
    printf("================================================\n\n");
}

void loading(const char *msg) {
    // Removed loading animation for cleaner experience
}

/* Hash table simple implementations */
void ht_init() {
    memset(HT,0,sizeof(HT));
}
void ht_insert(int key) {
    int idx = key % 10007;
    HT[idx] = 1;
}
int ht_exists(int key) {
    return HT[key % 10007];
}

/* Queue simple implementations */
void queue_init() { QF=QR=QC=0; }
int queue_enqueue(int ride_id) {
    if (QC >= 500) return 0;
    Q[QR] = ride_id;
    QR = (QR+1) % 500;
    QC++;
    return 1;
}
int queue_dequeue(int *out) {
    if (QC == 0) return 0;
    *out = Q[QF];
    QF = (QF+1) % 500;
    QC--;
    return 1;
}
int queue_peek(int *out) {
    if (QC==0) return 0;
    *out = Q[QF];
    return 1;
}
int queue_size() { return QC; }

/* Finance linked list */
void finance_init() { finance_head = NULL; }
void finance_add(int ride_id, int driver_id, float amount) {
    FinanceNode *n = malloc(sizeof(FinanceNode));
    n->ride_id = ride_id; n->driver_id = driver_id; n->amount = amount; n->next = finance_head;
    finance_head = n;
}
void finance_show_for_driver(int driver_id) {
    FinanceNode *p = finance_head; int found=0;
    while (p) {
        if (p->driver_id == driver_id) {
            printf("Ride %d | Amount %.2f\n", p->ride_id, p->amount);
            found = 1;
        }
        p = p->next;
    }
    if (!found) printf("No finance records in memory (check payments file too).\n");
}

/* stub wrappers for file-based implementations (defined in modules) */
extern void user_register();
extern void user_login();
extern void driver_login();
extern int admin_login();
extern void admin_menu();

/* Initialization: load hash tables etc by scanning users.dat and drivers.dat */
int load_ids_into_hashtable() {
    /* users */
    FILE *fu = fopen(USERS_DAT,"rb");
    if (fu) {
        User u;
        while (fread(&u,sizeof(User),1,fu)==1) ht_insert(u.user_id);
        fclose(fu);
    }
    /* drivers */
    FILE *fd = fopen(DRIVERS_DAT,"rb");
    if (fd) {
        Driver d;
        while (fread(&d,sizeof(Driver),1,fd)==1) ht_insert(d.driver_id);
        fclose(fd);
    }
    return 1;
}

void create_default_drivers() {
    FILE *f = fopen(DRIVERS_DAT, "rb");
    if (f) {
        fclose(f);
        return; /* drivers already exist */
    }
    
    Driver drivers[5] = {
        {1000, "Rajesh Kumar", "9876543210", "free"},
        {1001, "Suresh Babu", "9876543211", "free"},
        {1002, "Mahesh Reddy", "9876543212", "free"},
        {1003, "Ganesh Rao", "9876543213", "free"},
        {1004, "Ramesh Singh", "9876543214", "free"}
    };
    
    f = fopen(DRIVERS_DAT, "wb");
    if (f) {
        fwrite(drivers, sizeof(Driver), 5, f);
        fclose(f);
    }
    
    FILE *t = fopen(DRIVERS_TXT, "w");
    if (t) {
        for (int i = 0; i < 5; i++) {
            fprintf(t, "%d|%s|%s|%s\n", drivers[i].driver_id, 
                   drivers[i].name, drivers[i].phone, drivers[i].status);
        }
        fclose(t);
    }
}

void init_system() {
    ht_init();
    queue_init();
    finance_init();
    create_default_drivers();
    load_ids_into_hashtable();
    
    FILE *fl = fopen(LOCATIONS_TXT,"r");
    if (!fl) {
        fl = fopen(LOCATIONS_TXT,"w");
        if (fl) {
            fprintf(fl, "Reva Kattigenahalli 3\n");
            fprintf(fl, "Kattigenahalli Bagalur 4\n");
            fprintf(fl, "Bagalur Yelahanka 6\n");
            fprintf(fl, "Yelahanka Hebbal 7\n");
            fprintf(fl, "Hebbal KRpuram 8\n");
            fprintf(fl, "Reva KRpuram 10\n");
            fprintf(fl, "Reva Yelahanka 12\n");
            fprintf(fl, "Bagalur Hebbal 5\n");
            fprintf(fl, "Kattigenahalli Hebbal 9\n");
            fprintf(fl, "Reva Bagalur 8\n");
            fclose(fl);
        }
    } else fclose(fl);
}

int main() {
    init_system();
    int choice;
    while (1) {
        show_header("MAIN MENU");
        printf("+----------------------------------------------+\n");
        printf("|  [1] User Registration                       |\n");
        printf("|  [2] User Login                              |\n");
        printf("|  [3] Driver Login                            |\n");
        printf("|  [4] Admin Panel                             |\n");
        printf("|  [5] Exit System                             |\n");
        printf("+----------------------------------------------+\n\n");
        printf("Enter your choice (1-5): ");
        
        if (scanf("%d%*c", &choice)!=1) { 
            printf("\n[ERROR] Invalid input! Please enter a number.\n");
            while(getchar()!='\n'); 
            printf("\nPress Enter to continue...");
            getchar();
            continue; 
        }
        
        if (choice==1) {
            user_register();
        } else if (choice==2) {
            user_login();
        } else if (choice==3) {
            driver_login();
        } else if (choice==4) {
            if (admin_login()) admin_menu();
        } else if (choice==5) {
            show_header("GOODBYE!");
            printf("Thank you for using RideX! Safe travels!\n\n");
            break;
        } else {
            printf("\n[ERROR] Invalid choice! Please select 1-5.\n");
        }
        printf("\nPress Enter to continue...");
        getchar();
    }
    return 0;
}
