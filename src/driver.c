#include "ridex.h"

/* External functions/variables from main.c */
extern void show_header(const char *title);
extern int queue_dequeue(int *out_ride_id);
extern int queue_peek(int *out_ride_id);
extern int queue_size();
extern void finance_add(int ride_id, int driver_id, float amount);
extern void finance_show_for_driver(int driver_id);

/* file helpers */
extern int find_driver_by_phone(const char *phone, Driver *out);
extern int find_driver_by_id(int id, Driver *out);
extern void append_driver(const Driver *d);
extern void append_driver_txt(const Driver *d);
extern void append_payment(const Payment *p);
extern void append_payment_txt(const Payment *p);
extern int load_ride_by_id(int rid, Ride *out);
extern void update_ride_record(const Ride *r);
extern int get_next_payment_id();

/* get next payment id */
int get_next_payment_id() {
    FILE *f = fopen(PAYMENTS_DAT,"rb");
    int maxid = 0;
    if (!f) return 1;
    Payment p;
    while (fread(&p,sizeof(Payment),1,f)==1) if (p.payment_id > maxid) maxid = p.payment_id;
    fclose(f);
    return maxid+1;
}

/* Driver login & menu */
void driver_menu_loop(Driver d) {
    int ch;
    while (1) {
        show_header("DRIVER DASHBOARD");
        printf("Welcome %s (Driver ID: %d)\n", d.name, d.driver_id);
        printf("Pending Rides in Queue: %d\n\n", queue_size());
        
        printf("+----------------------------------------------+\n");
        printf("|  [1] View Next Pending Ride                 |\n");
        printf("|  [2] Accept Next Ride                       |\n");
        printf("|  [3] Complete a Ride                         |\n");
        printf("|  [4] View My Earnings                        |\n");
        printf("|  [5] Logout                                  |\n");
        printf("+----------------------------------------------+\n\n");
        printf("Choose option (1-5): ");
        
        if (scanf("%d%*c",&ch)!=1) { 
            printf("\n[ERROR] Invalid input!\n");
            while(getchar()!='\n'); 
            printf("\nPress Enter to continue...");
            getchar();
            continue; 
        }
        
        if (ch==1) {
            int rid;
            if (queue_peek(&rid)) {
                Ride r; if (load_ride_by_id(rid,&r)) {
                    printf("\n+----------------------------------------------+\n");
                    printf("|              NEXT RIDE REQUEST               |\n");
                    printf("+----------------------------------------------+\n");
                    printf("| Ride ID: %-33d |\n", r.ride_id);
                    printf("| User ID: %-32d |\n", r.user_id);
                    printf("| Route: %s -> %-25s |\n", r.pickup, r.dropoff);
                    printf("| Fare: Rs.%.2f %-30s |\n", r.fare, "");
                    printf("| Status: %-33s |\n", r.status);
                    printf("+----------------------------------------------+\n");
                } else printf("\n[ERROR] Queue inconsistent.\n");
            } else printf("\n[INFO] No pending rides.\n");
            printf("\nPress Enter to continue...");
            getchar();
        } else if (ch==2) {
            int rid;
            if (!queue_dequeue(&rid)) { 
                printf("\n[INFO] No rides to accept.\n"); 
                printf("\nPress Enter to continue...");
                getchar();
                continue; 
            }
            Ride r; 
            if (!load_ride_by_id(rid,&r)) { 
                printf("\n[ERROR] Ride not found.\n"); 
                printf("\nPress Enter to continue...");
                getchar();
                continue; 
            }
            r.driver_id = d.driver_id;
            strcpy(r.status,"accepted");
            update_ride_record(&r);
            printf("\n[SUCCESS] Successfully accepted ride %d!\n", r.ride_id);
            printf("\nPress Enter to continue...");
            getchar();
        } else if (ch==3) {
            int rid; 
            printf("\nEnter ride ID to complete: "); 
            if (scanf("%d%*c",&rid)!=1) { 
                printf("\n[ERROR] Invalid input!\n");
                while(getchar()!='\n'); 
                printf("\nPress Enter to continue...");
                getchar();
                continue; 
            }
            Ride r; 
            if (!load_ride_by_id(rid,&r)) { 
                printf("\n[ERROR] Ride not found.\n"); 
                printf("\nPress Enter to continue...");
                getchar();
                continue; 
            }
            if (r.driver_id != d.driver_id) { 
                printf("\n[ERROR] You are not assigned to this ride.\n"); 
                printf("\nPress Enter to continue...");
                getchar();
                continue; 
            }
            strcpy(r.status,"completed");
            r.completed_at = time(NULL);
            update_ride_record(&r);
            
            Payment p; memset(&p,0,sizeof(p));
            p.payment_id = get_next_payment_id();
            p.ride_id = r.ride_id;
            p.driver_id = d.driver_id;
            p.amount = r.fare;
            p.paid_at = time(NULL);
            append_payment(&p); append_payment_txt(&p);
            finance_add(r.ride_id, d.driver_id, p.amount);
            
            printf("\n[SUCCESS] Ride %d completed successfully!\n", r.ride_id);
            printf("Payment of Rs.%.2f recorded.\n", p.amount);
            printf("\nPress Enter to continue...");
            getchar();
        } else if (ch==4) {
            printf("\nYour Earnings Summary:\n\n");
            finance_show_for_driver(d.driver_id);
            show_payments_for_driver(d.driver_id);
            printf("\nPress Enter to continue...");
            getchar();
        } else if (ch==5) {
            printf("\n[SUCCESS] Driver logged out successfully!\n");
            break;
        } else {
            printf("\n[ERROR] Invalid choice! Please select 1-5.\n");
            printf("\nPress Enter to continue...");
            getchar();
        }
    }
}

void driver_login() {
    show_header("DRIVER LOGIN");
    int attempts = 3;
    while (attempts--) {
        char phone[MAX_PHONE];
        printf("Phone: "); fgets(phone, MAX_PHONE, stdin); phone[strcspn(phone,"\n")] = 0;
        Driver d;
        if (find_driver_by_phone(phone,&d)) { driver_menu_loop(d); return; }
        else printf("Driver not found. Attempts left %d\n", attempts);
    }
    printf("Returning to main menu.\n");
}
