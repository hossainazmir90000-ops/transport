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
#define USERS_FILE "tms_users.csv"
#define RESERVATIONS_FILE "tms_reservations.csv"

#define ADMIN_EMAIL "admin@transport.com"
#define ADMIN_PASS "Admin@123"
#define ADMIN_NAME "System Admin"

#define MAX_TRANSPORTS 100
#define MAX_SEATS 20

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
} Transport;

typedef struct {
    char name[50];
    char email[100];
    char phone[25];
    char password[50];
} User;

typedef struct {
    int reservationId;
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

static int loadTransports(Transport *list, int maxCount) {
    FILE *fp = fopen(TRANSPORT_FILE, "r");
    if (!fp) {
        return 0;
    }

    char line[400];
    int count = 0;

    while (count < maxCount && fgets(line, sizeof(line), fp) != NULL) {
        line[strcspn(line, "\r\n")] = '\0';
        if (line[0] == '\0') {
            continue;
        }
        Transport t;
        if (sscanf(line, "%d,%49[^,],%79[^,],%24[^,],%24[^,],%lf,%49[^,],%d,%d",
                   &t.id, t.name, t.route, t.departureTime, t.arrivalTime,
                   &t.fare, t.driverName, &t.totalSeats, &t.availableSeats) == 9) {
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
        fprintf(fp, "%d,%s,%s,%s,%s,%.2f,%s,%d,%d\n",
                list[i].id, list[i].name, list[i].route,
                list[i].departureTime, list[i].arrivalTime,
                list[i].fare, list[i].driverName,
                list[i].totalSeats, list[i].availableSeats);
    }

    fclose(fp);
    return 1;
}

static int loadReservations(Reservation *list, int maxCount) {
    FILE *fp = fopen(RESERVATIONS_FILE, "r");
    if (!fp) {
        return 0;
    }

    char line[500];
    int count = 0;

    while (count < maxCount && fgets(line, sizeof(line), fp) != NULL) {
        line[strcspn(line, "\r\n")] = '\0';
        if (line[0] == '\0') {
            continue;
        }
        Reservation r;
        if (sscanf(line, "%d,%d,%49[^,],%79[^,],%24[^,],%24[^,],%9[^,],%49[^,],%24[^,],%lf,%24[^,],%19[^\n]",
                   &r.reservationId, &r.transportId, r.transportName, r.route,
                   r.departureDate, r.departureTime, r.seatCode,
                   r.passengerName, r.contact, &r.fare, r.paymentMethod, r.status) == 12) {
            list[count++] = r;
        }
    }

    fclose(fp);
    return count;
}

static int saveReservations(const Reservation *list, int count) {
    FILE *fp = fopen(RESERVATIONS_FILE, "w");
    if (!fp) {
        printf("Error saving %s\n", RESERVATIONS_FILE);
        return 0;
    }

    for (int i = 0; i < count; i++) {
        fprintf(fp, "%d,%d,%s,%s,%s,%s,%s,%s,%s,%.2f,%s,%s\n",
                list[i].reservationId, list[i].transportId, list[i].transportName,
                list[i].route, list[i].departureDate, list[i].departureTime,
                list[i].seatCode, list[i].passengerName, list[i].contact,
                list[i].fare, list[i].paymentMethod, list[i].status);
    }

    fclose(fp);
    return 1;
}

static void showWelcomeAndMission(void) {
    printf("\n============================================================\n");
    printf("              TRANSPORT MANAGEMENT SYSTEM\n");
    printf("============================================================\n");
    printf("  Developer : Transport Management System Project\n");
    printf("  Mission   : Make every journey easy, safe and comfortable\n");
    printf("  Vision    : Automated & transparent transport resource system\n");
    printf("============================================================\n");
    printf("Press any key to continue...\n");
    fflush(stdout);
    (void)getKeyNoEcho();
}

// ---------------- ADMIN PANEL ----------------

static int adminLogin(void) {
    while (1) {
        char email[100];
        char password[50];

        printf("\n--- ADMIN LOGIN ---\n");
        readLine("Enter Email: ", email, sizeof(email));
        inputPasswordHidden(password, sizeof(password));

        if (strcmp(email, ADMIN_EMAIL) == 0 && strcmp(password, ADMIN_PASS) == 0) {
            printf("\nLogin Successful! Current User: %s\n", ADMIN_NAME);
            return 1;
        }

        printf("\nInvalid Email or Password!\n");
        if (readYesNo("Do you want to try login again? (Y/N): ") == 'N') {
            return 0;
        }
    }
}

static void insertTransport(void) {
    Transport list[MAX_TRANSPORTS];
    int count = loadTransports(list, MAX_TRANSPORTS);

    while (1) {
        if (count >= MAX_TRANSPORTS) {
            printf("Transport storage full!\n");
            break;
        }

        Transport t;
        printf("\n--- INSERT TRANSPORT INFORMATION ---\n");
        printf("Enter Transport ID: ");
        if (!readInt(&t.id) || t.id <= 0) {
            printf("Invalid Transport ID!\n");
            continue;
        }

        int exists = 0;
        for (int i = 0; i < count; i++) {
            if (list[i].id == t.id) {
                exists = 1;
                break;
            }
        }
        if (exists) {
            printf("Transport ID already exists!\n");
            continue;
        }

        readLine("Enter Transport Name: ", t.name, sizeof(t.name));
        sanitizeField(t.name);

        readLine("Enter Route (e.g. Dhaka-CoxsBazar): ", t.route, sizeof(t.route));
        sanitizeField(t.route);

        readLine("Enter Departure Time: ", t.departureTime, sizeof(t.departureTime));
        sanitizeField(t.departureTime);

        readLine("Enter Arrival Time: ", t.arrivalTime, sizeof(t.arrivalTime));
        sanitizeField(t.arrivalTime);

        printf("Enter Ticket Price: ");
        if (!readDouble(&t.fare) || t.fare <= 0) {
            printf("Invalid ticket price!\n");
            continue;
        }

        readLine("Enter Driver Name: ", t.driverName, sizeof(t.driverName));
        sanitizeField(t.driverName);

        printf("Enter Total Seats (Max %d): ", MAX_SEATS);
        if (!readInt(&t.totalSeats) || t.totalSeats <= 0 || t.totalSeats > MAX_SEATS) {
            printf("Invalid seat count!\n");
            continue;
        }
        t.availableSeats = t.totalSeats;

        list[count++] = t;
        if (saveTransports(list, count)) {
            printf("Information inserted successfully!\n");
        }

        if (readYesNo("Add another record? (Y/N): ") == 'N') {
            break;
        }
    }
}

static void viewPanel(void) {
    int choice;
    do {
        printf("\n--- VIEW PANEL ---\n");
        printf("1. View Transport Info\n");
        printf("2. View Seating Info\n");
        printf("3. View Registered User Info\n");
        printf("4. View Reservation Info\n");
        printf("0. Back to Admin Panel\n");
        printf("Enter choice: ");

        if (!readInt(&choice)) {
            printf("Invalid input!\n");
            choice = -1;
            continue;
        }

        if (choice == 1) {
            Transport list[MAX_TRANSPORTS];
            int count = loadTransports(list, MAX_TRANSPORTS);
            printf("\n--- TRANSPORT INFO ---\n");
            for (int i = 0; i < count; i++) {
                printf("ID: %d | Bus: %s | Route: %s | Dep: %s | Arr: %s | Fare: %.2f | Driver: %s\n",
                       list[i].id, list[i].name, list[i].route,
                       list[i].departureTime, list[i].arrivalTime,
                       list[i].fare, list[i].driverName);
            }
            if (count == 0) {
                printf("No transport info available.\n");
            }
        } else if (choice == 2) {
            Transport list[MAX_TRANSPORTS];
            int count = loadTransports(list, MAX_TRANSPORTS);
            printf("\n--- SEATING INFO ---\n");
            for (int i = 0; i < count; i++) {
                printf("ID: %d | Bus: %s | Available Seats: %d / %d\n",
                       list[i].id, list[i].name, list[i].availableSeats, list[i].totalSeats);
            }
            if (count == 0) {
                printf("No seating info available.\n");
            }
        } else if (choice == 3) {
            FILE *fp = fopen(USERS_FILE, "r");
            printf("\n--- REGISTERED USER INFO ---\n");
            if (!fp) {
                printf("No registered users yet.\n");
            } else {
                char line[250];
                int idx = 0;
                while (fgets(line, sizeof(line), fp) != NULL) {
                    line[strcspn(line, "\r\n")] = '\0';
                    User u;
                    if (sscanf(line, "%49[^,],%99[^,],%24[^,],%49[^\n]",
                               u.name, u.email, u.phone, u.password) == 4) {
                        printf("%d. Name: %s | Email: %s | Phone: %s\n", ++idx, u.name, u.email, u.phone);
                    }
                }
                fclose(fp);
                if (idx == 0) {
                    printf("No registered users yet.\n");
                }
            }
        } else if (choice == 4) {
            Reservation list[300];
            int count = loadReservations(list, 300);
            printf("\n--- RESERVATION INFO ---\n");
            for (int i = 0; i < count; i++) {
                printf("ResID: %d | Bus: %s (%d) | Date: %s | Seat: %s | Passenger: %s | Phone: %s | Fare: %.2f | Pay: %s | %s\n",
                       list[i].reservationId, list[i].transportName, list[i].transportId,
                       list[i].departureDate, list[i].seatCode, list[i].passengerName,
                       list[i].contact, list[i].fare, list[i].paymentMethod, list[i].status);
            }
            if (count == 0) {
                printf("No reservations found.\n");
            }
        } else if (choice != 0) {
            printf("Invalid choice!\n");
        }
    } while (choice != 0);
}

static void updateTransport(void) {
    Transport list[MAX_TRANSPORTS];
    int count = loadTransports(list, MAX_TRANSPORTS);
    if (count == 0) {
        printf("No transport records to update.\n");
        return;
    }

    int id;
    printf("\n--- UPDATE TRANSPORT INFORMATION ---\n");
    printf("Enter Transport ID to update: ");
    if (!readInt(&id)) {
        printf("Invalid ID!\n");
        return;
    }

    for (int i = 0; i < count; i++) {
        if (list[i].id == id) {
            char buf[100];
            readLine("New Transport Name ('-' to keep): ", buf, sizeof(buf));
            if (strcmp(buf, "-") != 0 && buf[0] != '\0') {
                sanitizeField(buf);
                snprintf(list[i].name, sizeof(list[i].name), "%s", buf);
            }

            readLine("New Route ('-' to keep): ", buf, sizeof(buf));
            if (strcmp(buf, "-") != 0 && buf[0] != '\0') {
                sanitizeField(buf);
                snprintf(list[i].route, sizeof(list[i].route), "%s", buf);
            }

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
            printf("New Ticket Price: ");
            if (readDouble(&newFare) && newFare > 0) {
                list[i].fare = newFare;
            }

            readLine("New Driver Name ('-' to keep): ", buf, sizeof(buf));
            if (strcmp(buf, "-") != 0 && buf[0] != '\0') {
                sanitizeField(buf);
                snprintf(list[i].driverName, sizeof(list[i].driverName), "%s", buf);
            }

            if (saveTransports(list, count)) {
                printf("Information updated successfully!\n");
            }
            return;
        }
    }

    printf("Transport ID %d not found!\n", id);
}

static void deleteTransport(void) {
    Transport list[MAX_TRANSPORTS];
    int count = loadTransports(list, MAX_TRANSPORTS);
    if (count == 0) {
        printf("No transport records to delete.\n");
        return;
    }

    int id;
    printf("\n--- DELETE TRANSPORT INFORMATION ---\n");
    printf("Enter Transport ID to delete: ");
    if (!readInt(&id)) {
        printf("Invalid ID!\n");
        return;
    }

    Transport updated[MAX_TRANSPORTS];
    int newCount = 0;
    int found = 0;

    for (int i = 0; i < count; i++) {
        if (list[i].id == id) {
            found = 1;
        } else {
            updated[newCount++] = list[i];
        }
    }

    if (!found) {
        printf("Transport ID %d not found!\n", id);
        return;
    }

    if (saveTransports(updated, newCount)) {
        printf("Information deleted successfully!\n");
    }
}

static void manageAccounts(void) {
    Reservation list[300];
    int count = loadReservations(list, 300);
    double totalIncome = 0.0;
    int activeCount = 0;

    for (int i = 0; i < count; i++) {
        if (strcmp(list[i].status, "RESERVED") == 0) {
            totalIncome += list[i].fare;
            activeCount++;
        }
    }

    printf("\n--- MANAGE ACCOUNTS ---\n");
    printf("Active Ticket Bookings : %d\n", activeCount);
    printf("Total Ticket Revenue   : %.2f\n", totalIncome);
}

static void adminPanel(void) {
    int choice;
    do {
        printf("\n========================================\n");
        printf("             ADMIN PANEL\n");
        printf("========================================\n");
        printf("1. Insert Transport\n");
        printf("2. View Panel\n");
        printf("3. Update Transport\n");
        printf("4. Delete Transport\n");
        printf("5. Manage Accounts\n");
        printf("0. Logout\n");
        printf("Enter choice: ");

        if (!readInt(&choice)) {
            printf("Invalid input!\n");
            choice = -1;
            continue;
        }

        switch (choice) {
            case 1:
                insertTransport();
                break;
            case 2:
                viewPanel();
                break;
            case 3:
                updateTransport();
                break;
            case 4:
                deleteTransport();
                break;
            case 5:
                manageAccounts();
                break;
            case 0:
                printf("Logged out from Admin Panel.\n");
                break;
            default:
                printf("Invalid choice!\n");
        }
    } while (choice != 0);
}

// ---------------- USER PANEL ----------------

static void userSignUp(void) {
    User u;
    printf("\n--- USER SIGN UP ---\n");
    readLine("Enter Name: ", u.name, sizeof(u.name));
    sanitizeField(u.name);
    readLine("Enter Email: ", u.email, sizeof(u.email));
    sanitizeField(u.email);
    readLine("Enter Phone: ", u.phone, sizeof(u.phone));
    sanitizeField(u.phone);
    inputPasswordHidden(u.password, sizeof(u.password));

    FILE *fp = fopen(USERS_FILE, "a");
    if (!fp) {
        printf("Unable to open %s\n", USERS_FILE);
        return;
    }

    fprintf(fp, "%s,%s,%s,%s\n", u.name, u.email, u.phone, u.password);
    fclose(fp);
    printf("Sign up successful!\n");
}

static int userLogin(char *currentUserOut, size_t size) {
    char email[100];
    char password[50];

    printf("\n--- USER LOGIN ---\n");
    readLine("Enter Email: ", email, sizeof(email));
    inputPasswordHidden(password, sizeof(password));

    FILE *fp = fopen(USERS_FILE, "r");
    if (!fp) {
        printf("No registered user found! Sign up first.\n");
        return 0;
    }

    char line[250];
    while (fgets(line, sizeof(line), fp) != NULL) {
        line[strcspn(line, "\r\n")] = '\0';
        User u;
        if (sscanf(line, "%49[^,],%99[^,],%24[^,],%49[^\n]",
                   u.name, u.email, u.phone, u.password) == 4) {
            if (strcmp(u.email, email) == 0 && strcmp(u.password, password) == 0) {
                fclose(fp);
                if (currentUserOut && size > 0) {
                    snprintf(currentUserOut, size, "%s", u.name);
                }
                printf("Login Successful! Current User: %s\n", u.name);
                return 1;
            }
        }
    }

    fclose(fp);
    printf("Invalid user email or password!\n");
    return 0;
}

static void availableOperators(void) {
    Transport list[MAX_TRANSPORTS];
    int count = loadTransports(list, MAX_TRANSPORTS);
    printf("\n--- AVAILABLE OPERATORS ---\n");
    for (int i = 0; i < count; i++) {
        printf("%d. %s (Transport ID: %d | Driver: %s)\n",
               i + 1, list[i].name, list[i].id, list[i].driverName);
    }
    if (count == 0) {
        printf("No operators available.\n");
    }
}

static void availableRoutes(void) {
    Transport list[MAX_TRANSPORTS];
    int count = loadTransports(list, MAX_TRANSPORTS);
    printf("\n--- AVAILABLE ROUTES ---\n");
    for (int i = 0; i < count; i++) {
        printf("Transport ID: %d | Route: %s | Ticket Fare: %.2f\n",
               list[i].id, list[i].route, list[i].fare);
    }
    if (count == 0) {
        printf("No routes available.\n");
    }
}

static void routeDetailsWithSchedule(void) {
    Transport list[MAX_TRANSPORTS];
    int count = loadTransports(list, MAX_TRANSPORTS);
    printf("\n--- ROUTE DETAILS WITH SCHEDULE ---\n");
    for (int i = 0; i < count; i++) {
        printf("ID: %d | Transport: %s | Route: %s | Dep: %s | Arr: %s | Fare: %.2f | Seats Left: %d\n",
               list[i].id, list[i].name, list[i].route,
               list[i].departureTime, list[i].arrivalTime,
               list[i].fare, list[i].availableSeats);
    }
    if (count == 0) {
        printf("No schedules available.\n");
    }
}

static int seatAlreadyBooked(const Reservation *list, int count, int transportId, const char *date, const char *seat) {
    for (int i = 0; i < count; i++) {
        if (list[i].transportId == transportId &&
            strcmp(list[i].departureDate, date) == 0 &&
            strcmp(list[i].seatCode, seat) == 0 &&
            strcmp(list[i].status, "RESERVED") == 0) {
            return 1;
        }
    }
    return 0;
}

static void bookReservation(void) {
    Transport buses[MAX_TRANSPORTS];
    int busCount = loadTransports(buses, MAX_TRANSPORTS);
    if (busCount == 0) {
        printf("No transports available for booking.\n");
        return;
    }

    int mode;
    printf("\n--- BOOK RESERVATION ---\n");
    printf("1. Today's Schedule\n");
    printf("2. Search Schedule by Route\n");
    printf("Enter choice: ");
    if (!readInt(&mode)) {
        printf("Invalid input!\n");
        return;
    }

    if (mode == 2) {
        char query[80];
        readLine("Enter route keyword to search: ", query, sizeof(query));
        printf("\n--- MATCHING SCHEDULES ---\n");
        int matches = 0;
        for (int i = 0; i < busCount; i++) {
            if (strstr(buses[i].route, query) != NULL) {
                printf("ID: %d | Bus: %s | Route: %s | Dep: %s | Arr: %s | Fare: %.2f\n",
                       buses[i].id, buses[i].name, buses[i].route,
                       buses[i].departureTime, buses[i].arrivalTime, buses[i].fare);
                matches++;
            }
        }
        if (matches == 0) {
            printf("No matching route schedule found.\n");
            return;
        }
    } else {
        routeDetailsWithSchedule();
    }

    int tid;
    printf("\nEnter Transport ID to reserve: ");
    if (!readInt(&tid)) {
        printf("Invalid ID!\n");
        return;
    }

    int idx = -1;
    for (int i = 0; i < busCount; i++) {
        if (buses[i].id == tid) {
            idx = i;
            break;
        }
    }
    if (idx == -1) {
        printf("Transport ID not found!\n");
        return;
    }

    if (readYesNo("Proceed to reserve this transport? (Y/N): ") == 'N') {
        return;
    }

    char depDate[25];
    readLine("Enter Departure Date (e.g. 2026-12-10): ", depDate, sizeof(depDate));
    sanitizeField(depDate);

    Reservation resList[300];
    int resCount = loadReservations(resList, 300);

    printf("\nAvailable Seats:\n");
    for (int s = 1; s <= buses[idx].totalSeats; s++) {
        char code[10];
        snprintf(code, sizeof(code), "A%d", s);
        if (!seatAlreadyBooked(resList, resCount, buses[idx].id, depDate, code)) {
            printf("[%s] ", code);
        }
    }
    printf("\n");

    char chosenSeat[10];
    readLine("Enter Seat Code (e.g. A1): ", chosenSeat, sizeof(chosenSeat));
    for (size_t i = 0; chosenSeat[i] != '\0'; i++) {
        chosenSeat[i] = (char)toupper((unsigned char)chosenSeat[i]);
    }

    if (seatAlreadyBooked(resList, resCount, buses[idx].id, depDate, chosenSeat)) {
        printf("Seat %s is already taken on %s!\n", chosenSeat, depDate);
        return;
    }

    Reservation r;
    int maxId = 1000;
    for (int i = 0; i < resCount; i++) {
        if (resList[i].reservationId > maxId) {
            maxId = resList[i].reservationId;
        }
    }

    r.reservationId = maxId + 1;
    r.transportId = buses[idx].id;
    snprintf(r.transportName, sizeof(r.transportName), "%s", buses[idx].name);
    snprintf(r.route, sizeof(r.route), "%s", buses[idx].route);
    snprintf(r.departureDate, sizeof(r.departureDate), "%s", depDate);
    snprintf(r.departureTime, sizeof(r.departureTime), "%s", buses[idx].departureTime);
    snprintf(r.seatCode, sizeof(r.seatCode), "%s", chosenSeat);

    readLine("Enter Passenger Name: ", r.passengerName, sizeof(r.passengerName));
    sanitizeField(r.passengerName);
    readLine("Enter Contact Number: ", r.contact, sizeof(r.contact));
    sanitizeField(r.contact);
    r.fare = buses[idx].fare;

    int payOpt;
    printf("\nPayment Option:\n1. Debit / Credit Card\n2. bKash Wallet (*247#)\nEnter choice: ");
    if (!readInt(&payOpt)) {
        payOpt = 1;
    }
    if (payOpt == 2) {
        char ref[40];
        readLine("Dial *247# -> Send Money -> Enter bKash Txn/Ref: ", ref, sizeof(ref));
        snprintf(r.paymentMethod, sizeof(r.paymentMethod), "bKash");
    } else {
        char card[30];
        readLine("Enter Card Last 4 Digits / Ref: ", card, sizeof(card));
        snprintf(r.paymentMethod, sizeof(r.paymentMethod), "Card");
    }

    snprintf(r.status, sizeof(r.status), "RESERVED");

    if (resCount < 300) {
        resList[resCount++] = r;
        if (buses[idx].availableSeats > 0) {
            buses[idx].availableSeats--;
        }
        if (saveReservations(resList, resCount) && saveTransports(buses, busCount)) {
            printf("\nReservation Successful!\n");
            printf("Reservation ID: %d | Seat: %s | Fare: %.2f | Payment: %s\n",
                   r.reservationId, r.seatCode, r.fare, r.paymentMethod);
        }
    }
}

static void cancelReservation(void) {
    Reservation list[300];
    int count = loadReservations(list, 300);
    if (count == 0) {
        printf("No reservations found.\n");
        return;
    }

    int rid;
    printf("\n--- CANCEL RESERVATION ---\n");
    printf("Enter Reservation ID to cancel: ");
    if (!readInt(&rid)) {
        printf("Invalid ID!\n");
        return;
    }

    for (int i = 0; i < count; i++) {
        if (list[i].reservationId == rid) {
            if (strcmp(list[i].status, "CANCELLED") == 0) {
                printf("Reservation already cancelled.\n");
                return;
            }
            snprintf(list[i].status, sizeof(list[i].status), "CANCELLED");

            Transport buses[MAX_TRANSPORTS];
            int busCount = loadTransports(buses, MAX_TRANSPORTS);
            for (int b = 0; b < busCount; b++) {
                if (buses[b].id == list[i].transportId && buses[b].availableSeats < buses[b].totalSeats) {
                    buses[b].availableSeats++;
                    break;
                }
            }
            saveTransports(buses, busCount);
            saveReservations(list, count);
            printf("Reservation %d cancelled successfully!\n", rid);
            return;
        }
    }

    printf("Reservation ID %d not found!\n", rid);
}

static void ticketReservationMenu(void) {
    int opt;
    do {
        printf("\n--- TICKET RESERVATION PANEL ---\n");
        printf("1. Book Reservation\n");
        printf("2. Cancel Reservation\n");
        printf("0. Back to User Panel\n");
        printf("Enter choice: ");
        if (!readInt(&opt)) {
            printf("Invalid input!\n");
            opt = -1;
            continue;
        }
        if (opt == 1) {
            bookReservation();
        } else if (opt == 2) {
            cancelReservation();
        } else if (opt != 0) {
            printf("Invalid choice!\n");
        }
    } while (opt != 0);
}

static void helpDesk(void) {
    int opt;
    do {
        printf("\n--- HELP DESK ---\n");
        printf("1. FAQ\n");
        printf("2. About Us\n");
        printf("0. Back\n");
        printf("Enter choice: ");
        if (!readInt(&opt)) {
            printf("Invalid input!\n");
            opt = -1;
            continue;
        }
        if (opt == 1) {
            printf("- Select option 4 to reserve a seat with departure date and contact info.\n");
            printf("- Admin manages transport info, routes, schedules and accounts.\n");
        } else if (opt == 2) {
            printf("- Transport Management System built in C for easy bus schedule & seat booking.\n");
        }
    } while (opt != 0);
}

static void userPanel(void) {
    char currentUser[50] = "Guest";
    int choice;

    do {
        printf("\n========================================\n");
        printf("        USER PANEL (Current: %s)\n", currentUser);
        printf("========================================\n");
        printf("1. Available Operators\n");
        printf("2. Available Routes\n");
        printf("3. Route Details with Schedule\n");
        printf("4. Ticket Reservation\n");
        printf("5. Track Transport\n");
        printf("6. Help Desk\n");
        printf("7. User Sign Up\n");
        printf("8. User Login\n");
        printf("0. Exit\n");
        printf("Enter choice: ");

        if (!readInt(&choice)) {
            printf("Invalid input!\n");
            choice = -1;
            continue;
        }

        switch (choice) {
            case 1:
                availableOperators();
                break;
            case 2:
                availableRoutes();
                break;
            case 3:
                routeDetailsWithSchedule();
                break;
            case 4:
                ticketReservationMenu();
                break;
            case 5:
                printf("\n--- TRACK TRANSPORT ---\n");
                printf("Live GPS tracking feature is under development.\n");
                break;
            case 6:
                helpDesk();
                break;
            case 7:
                userSignUp();
                break;
            case 8:
                userLogin(currentUser, sizeof(currentUser));
                break;
            case 0:
                printf("Thank you for using Transport Management System!\n");
                break;
            default:
                printf("Invalid choice!\n");
        }
    } while (choice != 0);
}

int main(void) {
    showWelcomeAndMission();

    if (readYesNo("Open Admin Panel first? (Y/N): ") == 'Y') {
        if (adminLogin()) {
            adminPanel();
        }
    }

    userPanel();
    return 0;
}