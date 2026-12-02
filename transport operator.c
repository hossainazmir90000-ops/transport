#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#ifdef _WIN32
#include <conio.h>
#else
#include <termios.h>
#include <unistd.h>
#endif

#define TRANSPORT_FILE "tms_transports.csv"
#define RESERVATIONS_FILE "tms_reservations.csv"

#define FIXED_OPERATOR_NAME "Main Transport Operator"
#define FIXED_OPERATOR_EMAIL "operator@transport.com"
#define FIXED_OPERATOR_PASS "Operator@123"

#define MAX_TRANSPORTS 100
#define MAX_RESERVATIONS 300

typedef struct {
    int id;
    char name[50];
    char route[80];
    char departureTime[25];
    char arrivalTime[25];
    double fare;
    char driverName[50];
    int totalSeats;
    int availableSeats;
    char tripStatus[25];
} Transport;

typedef struct {
    int reservationId;
    char userEmail[100];
    int transportId;
    char transportName[50];
    char route[80];
    char departureDate[25];
    char departureTime[25];
    char seatCode[10];
    char passengerName[50];
    char contact[25];
    double fare;
    char paymentMethod[25];
    char status[20];
} Reservation;

static void clearBuffer(void) {
    int c;
    while ((c = getchar()) != '\n' && c != EOF) {
    }
}

static int readInt(int *out) {
    if (scanf("%d", out) != 1) {
        clearBuffer();
        return 0;
    }
    clearBuffer();
    return 1;
}

static int readDouble(double *out) {
    if (scanf("%lf", out) != 1) {
        clearBuffer();
        return 0;
    }
    clearBuffer();
    return 1;
}

static void readLine(const char *prompt, char *buf, size_t size) {
    printf("%s", prompt);
    fflush(stdout);
    if (fgets(buf, (int)size, stdin) == NULL) {
        buf[0] = '\0';
        return;
    }
    buf[strcspn(buf, "\r\n")] = '\0';
}

static void sanitizeField(char *str) {
    for (size_t i = 0; str[i] != '\0'; i++) {
        if (str[i] == ',') {
            str[i] = ';';
        }
    }
}

static int getKeyNoEcho(void) {
#ifdef _WIN32
    return _getch();
#else
    struct termios oldt, newt;
    int ch;
    tcgetattr(STDIN_FILENO, &oldt);
    newt = oldt;
    newt.c_lflag &= ~(ICANON | ECHO);
    tcsetattr(STDIN_FILENO, TCSANOW, &newt);
    ch = getchar();
    tcsetattr(STDIN_FILENO, TCSANOW, &oldt);
    return ch;
#endif
}

static char readYesNo(const char *prompt) {
    while (1) {
        printf("%s", prompt);
        fflush(stdout);
        int ch = getKeyNoEcho();
        char c = (char)toupper((unsigned char)ch);
        if (c == 'Y' || c == 'N') {
            printf("%c\n", c);
            return c;
        }
    }
}

// Password stays hidden ('*') by default; Tab toggles show/hide
static void inputPasswordHidden(char *pass, size_t maxLen) {
    size_t i = 0;
    int show = 0;

    printf("Password [Hidden - Tab to toggle]: ");
    fflush(stdout);

    while (1) {
        int ch = getKeyNoEcho();

        if (ch == '\r' || ch == '\n') {
            break;
        } else if (ch == '\t') {
            show = !show;
            printf("\rPassword [%s - Tab to toggle]: ", show ? "Shown " : "Hidden");
            for (size_t j = 0; j < i; j++) {
                printf("%c", show ? pass[j] : '*');
            }
            fflush(stdout);
        } else if ((ch == 8 || ch == 127) && i > 0) {
            i--;
            printf("\b \b");
            fflush(stdout);
        } else if (ch >= 32 && ch <= 126 && i < maxLen - 1) {
            pass[i++] = (char)ch;
            printf("%c", show ? ch : '*');
            fflush(stdout);
        }
    }

    pass[i] = '\0';
    printf("\n");
}

static void ensureDefaultTransportsIfEmpty(void) {
    FILE *check = fopen(TRANSPORT_FILE, "r");
    if (check != NULL) {
        int ch = fgetc(check);
        fclose(check);
        if (ch != EOF) {
            return;
        }
    }

    FILE *fp = fopen(TRANSPORT_FILE, "w");
    if (fp != NULL) {
        fprintf(fp, "101,Green Line Express,Dhaka-Chittagong,07:30 AM,01:30 PM,850.00,Rahim Mia,20,20,Scheduled\n");
        fprintf(fp, "102,Hanif Paribahan,Dhaka-Sylhet,09:00 AM,03:00 PM,700.00,Karim Ali,20,20,Scheduled\n");
        fprintf(fp, "103,Shohagh Travels,Ashulia-Dhaka,08:15 AM,09:45 AM,120.00,Jamal Uddin,16,16,Scheduled\n");
        fclose(fp);
    }
}

static int loadTransports(Transport *list, int maxCount) {
    FILE *fp = fopen(TRANSPORT_FILE, "r");
    if (!fp) {
        return 0;
    }

    char line[450];
    int count = 0;

    while (count < maxCount && fgets(line, sizeof(line), fp) != NULL) {
        line[strcspn(line, "\r\n")] = '\0';
        if (line[0] == '\0') {
            continue;
        }

        Transport t;
        int parsed = sscanf(line, "%d,%49[^,],%79[^,],%24[^,],%24[^,],%lf,%49[^,],%d,%d,%24[^\n]",
                            &t.id, t.name, t.route, t.departureTime, t.arrivalTime,
                            &t.fare, t.driverName, &t.totalSeats, &t.availableSeats, t.tripStatus);
        if (parsed == 9) {
            snprintf(t.tripStatus, sizeof(t.tripStatus), "Scheduled");
            list[count++] = t;
        } else if (parsed == 10) {
            list[count++] = t;
        }
    }

    fclose(fp);
    return count;
}

static int saveTransports(const Transport *list, int count) {
    FILE *fp = fopen(TRANSPORT_FILE, "w");
    if (!fp) {
        printf("Error saving %s\n", TRANSPORT_FILE);
        return 0;
    }

    for (int i = 0; i < count; i++) {
        fprintf(fp, "%d,%s,%s,%s,%s,%.2f,%s,%d,%d,%s\n",
                list[i].id, list[i].name, list[i].route,
                list[i].departureTime, list[i].arrivalTime,
                list[i].fare, list[i].driverName,
                list[i].totalSeats, list[i].availableSeats, list[i].tripStatus);
    }

    fclose(fp);
    return 1;
}

static int loadReservations(Reservation *list, int maxCount) {
    FILE *fp = fopen(RESERVATIONS_FILE, "r");
    if (!fp) {
        return 0;
    }

    char line[550];
    int count = 0;

    while (count < maxCount && fgets(line, sizeof(line), fp) != NULL) {
        line[strcspn(line, "\r\n")] = '\0';
        if (line[0] == '\0') {
            continue;
        }

        Reservation r;
        if (sscanf(line, "%d,%99[^,],%d,%49[^,],%79[^,],%24[^,],%24[^,],%9[^,],%49[^,],%24[^,],%lf,%24[^,],%19[^\n]",
                   &r.reservationId, r.userEmail, &r.transportId, r.transportName,
                   r.route, r.departureDate, r.departureTime, r.seatCode,
                   r.passengerName, r.contact, &r.fare, r.paymentMethod, r.status) == 13) {
            list[count++] = r;
        }
    }

    fclose(fp);
    return count;
}

// ---------------- FIXED OPERATOR LOGIN ----------------

static int operatorLogin(void) {
    while (1) {
        char email[100];
        char password[50];

        printf("\n====================================\n");
        printf("     TRANSPORT OPERATOR LOGIN\n");
        printf("====================================\n");
        readLine("Enter Operator Email: ", email, sizeof(email));
        inputPasswordHidden(password, sizeof(password));

        if (strcmp(email, FIXED_OPERATOR_EMAIL) == 0 && strcmp(password, FIXED_OPERATOR_PASS) == 0) {
            memset(password, 0, sizeof(password));
            printf("\nLogin Successful! Welcome, %s.\n", FIXED_OPERATOR_NAME);
            return 1;
        }

        memset(password, 0, sizeof(password));
        printf("\nInvalid Operator Email or Password!\n");
        if (readYesNo("Try logging in again? (Y/N): ") == 'N') {
            return 0;
        }
    }
}

// ---------------- OPERATOR OPERATIONS ----------------

static void viewAssignedTransports(void) {
    Transport list[MAX_TRANSPORTS];
    int count = loadTransports(list, MAX_TRANSPORTS);

    printf("\n--- ASSIGNED TRANSPORTS, ROUTES & SCHEDULES ---\n");
    if (count == 0) {
        printf("No transport records found.\n");
        return;
    }

    for (int i = 0; i < count; i++) {
        printf("ID: %d | Bus: %s | Route: %s | Dep: %s | Arr: %s | Fare: %.2f | Seats: %d/%d | Driver: %s | Status: %s\n",
               list[i].id, list[i].name, list[i].route,
               list[i].departureTime, list[i].arrivalTime,
               list[i].fare, list[i].availableSeats, list[i].totalSeats,
               list[i].driverName, list[i].tripStatus);
    }
}

static void updateScheduleAndFare(void) {
    Transport list[MAX_TRANSPORTS];
    int count = loadTransports(list, MAX_TRANSPORTS);
    if (count == 0) {
        printf("No transport records available.\n");
        return;
    }

    viewAssignedTransports();

    int id;
    printf("\nEnter Transport ID to update schedule/fare: ");
    if (!readInt(&id)) {
        printf("Invalid Transport ID!\n");
        return;
    }

    for (int i = 0; i < count; i++) {
        if (list[i].id == id) {
            char buf[80];
            readLine("New Departure Time ('-' to keep): ", buf, sizeof(buf));
            if (strcmp(buf, "-") != 0 && buf[0] != '\0') {
                sanitizeField(buf);
                snprintf(list[i].departureTime, sizeof(list[i].departureTime), "%s", buf);
            }

            readLine("New Arrival Time ('-' to keep): ", buf, sizeof(buf));
            if (strcmp(buf, "-") != 0 && buf[0] != '\0') {
                sanitizeField(buf);
                snprintf(list[i].arrivalTime, sizeof(list[i].arrivalTime), "%s", buf);
            }

            double newFare;
            printf("New Ticket Fare (current %.2f): ", list[i].fare);
            if (!readDouble(&newFare) || newFare <= 0) {
                printf("Invalid fare!\n");
                return;
            }
            list[i].fare = newFare;

            if (saveTransports(list, count)) {
                printf("Schedule and fare updated for Transport ID %d!\n", id);
            }
            return;
        }
    }

    printf("Transport ID %d not found!\n", id);
}

static void updateSeatAvailability(void) {
    Transport list[MAX_TRANSPORTS];
    int count = loadTransports(list, MAX_TRANSPORTS);
    if (count == 0) {
        printf("No transport records available.\n");
        return;
    }

    viewAssignedTransports();

    int id;
    printf("\nEnter Transport ID to update available seats: ");
    if (!readInt(&id)) {
        printf("Invalid Transport ID!\n");
        return;
    }

    for (int i = 0; i < count; i++) {
        if (list[i].id == id) {
            int avail;
            printf("Enter Available Seats (0 to %d): ", list[i].totalSeats);
            if (!readInt(&avail) || avail < 0 || avail > list[i].totalSeats) {
                printf("Invalid seat number!\n");
                return;
            }
            list[i].availableSeats = avail;

            if (saveTransports(list, count)) {
                printf("Available seats updated to %d/%d for Transport ID %d!\n",
                       list[i].availableSeats, list[i].totalSeats, id);
            }
            return;
        }
    }

    printf("Transport ID %d not found!\n", id);
}

static void viewPassengerReservations(void) {
    Reservation list[MAX_RESERVATIONS];
    int count = loadReservations(list, MAX_RESERVATIONS);

    printf("\n--- PASSENGER RESERVATIONS ---\n");
    if (count == 0) {
        printf("No passenger reservations found.\n");
        return;
    }

    for (int i = 0; i < count; i++) {
        printf("ResID: %d | Bus: %s (%d) | Date: %s | Seat: %s | Passenger: %s | Phone: %s | Fare: %.2f | Status: %s\n",
               list[i].reservationId, list[i].transportName, list[i].transportId,
               list[i].departureDate, list[i].seatCode, list[i].passengerName,
               list[i].contact, list[i].fare, list[i].status);
    }
}

static void updateTripStatus(void) {
    Transport list[MAX_TRANSPORTS];
    int count = loadTransports(list, MAX_TRANSPORTS);
    if (count == 0) {
        printf("No transport records available.\n");
        return;
    }

    viewAssignedTransports();

    int id;
    printf("\nEnter Transport ID to update trip status: ");
    if (!readInt(&id)) {
        printf("Invalid Transport ID!\n");
        return;
    }

    for (int i = 0; i < count; i++) {
        if (list[i].id == id) {
            int stOpt;
            printf("\nSelect Trip Status:\n");
            printf("1. Scheduled\n");
            printf("2. On Trip\n");
            printf("3. Completed\n");
            printf("4. Delayed\n");
            printf("Enter choice: ");
            if (!readInt(&stOpt)) {
                printf("Invalid input!\n");
                return;
            }

            if (stOpt == 1) {
                snprintf(list[i].tripStatus, sizeof(list[i].tripStatus), "Scheduled");
            } else if (stOpt == 2) {
                snprintf(list[i].tripStatus, sizeof(list[i].tripStatus), "On Trip");
            } else if (stOpt == 3) {
                snprintf(list[i].tripStatus, sizeof(list[i].tripStatus), "Completed");
            } else if (stOpt == 4) {
                snprintf(list[i].tripStatus, sizeof(list[i].tripStatus), "Delayed");
            } else {
                printf("Invalid status selection!\n");
                return;
            }

            if (saveTransports(list, count)) {
                printf("Trip status updated to '%s' for Transport ID %d!\n", list[i].tripStatus, id);
            }
            return;
        }
    }

    printf("Transport ID %d not found!\n", id);
}

static void operatorDashboard(void) {
    int choice;

    do {
        printf("\n============================================\n");
        printf("   TRANSPORT OPERATOR PANEL (%s)\n", FIXED_OPERATOR_NAME);
        printf("============================================\n");
        printf("1. View Assigned Transports & Routes\n");
        printf("2. Update Trip Schedule & Fare\n");
        printf("3. Update Seat Availability\n");
        printf("4. View Passenger Reservations\n");
        printf("5. Update Trip Status\n");
        printf("0. Logout\n");
        printf("Enter choice: ");

        if (!readInt(&choice)) {
            printf("Invalid input!\n");
            choice = -1;
            continue;
        }

        switch (choice) {
            case 1:
                viewAssignedTransports();
                break;
            case 2:
                updateScheduleAndFare();
                break;
            case 3:
                updateSeatAvailability();
                break;
            case 4:
                viewPassengerReservations();
                break;
            case 5:
                updateTripStatus();
                break;
            case 0:
                printf("Transport Operator Logout Successful!\n");
                break;
            default:
                printf("Invalid choice!\n");
        }
    } while (choice != 0);
}

int main(void) {
    ensureDefaultTransportsIfEmpty();

    while (1) {
        int opt;
        printf("\n====================================\n");
        printf("      TRANSPORT OPERATOR PORTAL\n");
        printf("====================================\n");
        printf("1. Transport Operator Login\n");
        printf("0. Exit\n");
        printf("Enter choice: ");

        if (!readInt(&opt)) {
            printf("Invalid input!\n");
            continue;
        }

        if (opt == 1) {
            if (operatorLogin()) {
                operatorDashboard();
            }
        } else if (opt == 0) {
            printf("Thank you!\n");
            return 0;
        } else {
            printf("Invalid choice!\n");
        }
    }
}