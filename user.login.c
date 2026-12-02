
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
#define COMPLAINTS_FILE "tms_complaints.csv"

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
} Transport;

typedef struct {
    char name[50];
    char email[100];
    char phone[25];
    char password[50];
} User;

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

static void ensureSampleTransportsIfEmpty(void) {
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
        fprintf(fp, "101,Green Line Express,Dhaka-Chittagong,07:30 AM,01:30 PM,850.00,Rahim Mia,20,20\n");
        fprintf(fp, "102,Hanif Paribahan,Dhaka-Sylhet,09:00 AM,03:00 PM,700.00,Karim Ali,20,20\n");
        fprintf(fp, "103,Shohagh Travels,Ashulia-Dhaka,08:15 AM,09:45 AM,120.00,Jamal Uddin,16,16\n");
        fclose(fp);
    }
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

static int saveReservations(const Reservation *list, int count) {
    FILE *fp = fopen(RESERVATIONS_FILE, "w");
    if (!fp) {
        printf("Error saving %s\n", RESERVATIONS_FILE);
        return 0;
    }

    for (int i = 0; i < count; i++) {
        fprintf(fp, "%d,%s,%d,%s,%s,%s,%s,%s,%s,%s,%.2f,%s,%s\n",
                list[i].reservationId, list[i].userEmail, list[i].transportId,
                list[i].transportName, list[i].route, list[i].departureDate,
                list[i].departureTime, list[i].seatCode, list[i].passengerName,
                list[i].contact, list[i].fare, list[i].paymentMethod, list[i].status);
    }

    fclose(fp);
    return 1;
}

// ---------------- USER REGISTRATION & LOGIN ----------------

static int userEmailExists(const char *email) {
    FILE *fp = fopen(USERS_FILE, "r");
    if (!fp) {
        return 0;
    }

    char line[260];
    User u;
    while (fgets(line, sizeof(line), fp) != NULL) {
        line[strcspn(line, "\r\n")] = '\0';
        if (sscanf(line, "%49[^,],%99[^,],%24[^,],%49[^\n]",
                   u.name, u.email, u.phone, u.password) == 4) {
            if (strcmp(u.email, email) == 0) {
                fclose(fp);
                return 1;
            }
        }
    }

    fclose(fp);
    return 0;
}

static void userRegistration(void) {
    User u;
    char confirm[50];

    printf("\n====================================\n");
    printf("          USER REGISTRATION\n");
    printf("====================================\n");
    readLine("Enter Full Name: ", u.name, sizeof(u.name));
    sanitizeField(u.name);

    readLine("Enter Email: ", u.email, sizeof(u.email));
    sanitizeField(u.email);

    readLine("Enter Phone Number: ", u.phone, sizeof(u.phone));
    sanitizeField(u.phone);

    if (u.name[0] == '\0' || u.email[0] == '\0') {
        printf("Name and email cannot be empty!\n");
        return;
    }

    if (userEmailExists(u.email)) {
        printf("An account with this email already exists!\n");
        return;
    }

    inputPasswordHidden(u.password, sizeof(u.password));
    printf("Confirm ");
    inputPasswordHidden(confirm, sizeof(confirm));

    if (strcmp(u.password, confirm) != 0) {
        printf("Password does not match!\n");
        memset(u.password, 0, sizeof(u.password));
        memset(confirm, 0, sizeof(confirm));
        return;
    }
    memset(confirm, 0, sizeof(confirm));

    FILE *fp = fopen(USERS_FILE, "a");
    if (!fp) {
        printf("Unable to open %s\n", USERS_FILE);
        return;
    }

    fprintf(fp, "%s,%s,%s,%s\n", u.name, u.email, u.phone, u.password);
    fclose(fp);
    memset(u.password, 0, sizeof(u.password));
    printf("\nUser Registration Successful! You can now log in.\n");
}

static int userLogin(char *loggedNameOut, size_t nameSize, char *loggedEmailOut, size_t emailSize) {
    while (1) {
        char email[100];
        char password[50];

        printf("\n====================================\n");
        printf("             USER LOGIN\n");
        printf("====================================\n");
        readLine("Enter Email: ", email, sizeof(email));
        inputPasswordHidden(password, sizeof(password));

        FILE *fp = fopen(USERS_FILE, "r");
        if (!fp) {
            printf("\nNo registered user found! Please register first.\n");
            memset(password, 0, sizeof(password));
            return 0;
        }

        char line[260];
        int found = 0;
        while (fgets(line, sizeof(line), fp) != NULL) {
            line[strcspn(line, "\r\n")] = '\0';
            User u;
            if (sscanf(line, "%49[^,],%99[^,],%24[^,],%49[^\n]",
                       u.name, u.email, u.phone, u.password) == 4) {
                if (strcmp(u.email, email) == 0 && strcmp(u.password, password) == 0) {
                    found = 1;
                    if (loggedNameOut && nameSize > 0) {
                        snprintf(loggedNameOut, nameSize, "%s", u.name);
                    }
                    if (loggedEmailOut && emailSize > 0) {
                        snprintf(loggedEmailOut, emailSize, "%s", u.email);
                    }
                    break;
                }
            }
        }

        fclose(fp);
        memset(password, 0, sizeof(password));

        if (found) {
            printf("\nLogin Successful! Welcome, %s.\n", loggedNameOut);
            return 1;
        }

        printf("\nInvalid Email or Password!\n");
        if (readYesNo("Try logging in again? (Y/N): ") == 'N') {
            return 0;
        }
    }
}

// ---------------- USER OPERATIONS ----------------

static void showAvailableOperators(void) {
    Transport list[MAX_TRANSPORTS];
    int count = loadTransports(list, MAX_TRANSPORTS);

    printf("\n--- AVAILABLE OPERATORS ---\n");
    if (count == 0) {
        printf("No operators available.\n");
        return;
    }

    for (int i = 0; i < count; i++) {
        printf("%d. %s (ID: %d) | Driver: %s\n",
               i + 1, list[i].name, list[i].id, list[i].driverName);
    }
}

static void showAvailableRoutes(void) {
    Transport list[MAX_TRANSPORTS];
    int count = loadTransports(list, MAX_TRANSPORTS);

    printf("\n--- AVAILABLE ROUTES ---\n");
    if (count == 0) {
        printf("No routes available.\n");
        return;
    }

    for (int i = 0; i < count; i++) {
        printf("Transport ID: %d | Route: %s | Fare: %.2f\n",
               list[i].id, list[i].route, list[i].fare);
    }
}

static void showRouteDetailsWithSchedule(void) {
    Transport list[MAX_TRANSPORTS];
    int count = loadTransports(list, MAX_TRANSPORTS);

    printf("\n--- ROUTE DETAILS WITH SCHEDULE ---\n");
    if (count == 0) {
        printf("No schedule available.\n");
        return;
    }

    for (int i = 0; i < count; i++) {
        printf("ID: %d | Bus: %s | Route: %s | Dep: %s | Arr: %s | Fare: %.2f | Seats Left: %d/%d\n",
               list[i].id, list[i].name, list[i].route,
               list[i].departureTime, list[i].arrivalTime,
               list[i].fare, list[i].availableSeats, list[i].totalSeats);
    }
}

static int isSeatReserved(const Reservation *list, int count, int transportId, const char *date, const char *seat) {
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

static void bookReservation(const char *userEmail, const char *userName) {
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
        char keyword[80];
        readLine("Enter route to search (e.g. Dhaka): ", keyword, sizeof(keyword));
        printf("\n--- SEARCH RESULTS ---\n");
        int found = 0;
        for (int i = 0; i < busCount; i++) {
            if (strstr(buses[i].route, keyword) != NULL || strstr(buses[i].name, keyword) != NULL) {
                printf("ID: %d | Bus: %s | Route: %s | Dep: %s | Arr: %s | Fare: %.2f\n",
                       buses[i].id, buses[i].name, buses[i].route,
                       buses[i].departureTime, buses[i].arrivalTime, buses[i].fare);
                found++;
            }
        }
        if (found == 0) {
            printf("No matching schedule found!\n");
            return;
        }
    } else {
        showRouteDetailsWithSchedule();
    }

    int tid;
    printf("\nEnter Transport ID to reserve: ");
    if (!readInt(&tid)) {
        printf("Invalid Transport ID!\n");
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
        printf("Transport ID %d not found!\n", tid);
        return;
    }

    if (readYesNo("Proceed to reserve this transport? (Y/N): ") == 'N') {
        return;
    }

    char depDate[25];
    readLine("Enter Departure Date (e.g. 2026-12-03): ", depDate, sizeof(depDate));
    sanitizeField(depDate);

    Reservation resList[MAX_RESERVATIONS];
    int resCount = loadReservations(resList, MAX_RESERVATIONS);

    printf("\nAvailable Seats:\n");
    int anyFree = 0;
    for (int s = 1; s <= buses[idx].totalSeats; s++) {
        char code[10];
        snprintf(code, sizeof(code), "A%d", s);
        if (!isSeatReserved(resList, resCount, buses[idx].id, depDate, code)) {
            printf("[%s] ", code);
            anyFree = 1;
        }
    }
    printf("\n");

    if (!anyFree) {
        printf("No free seats on %s for this transport!\n", depDate);
        return;
    }

    char chosenSeat[10];
    readLine("Enter Seat Number (e.g. A1): ", chosenSeat, sizeof(chosenSeat));
    for (size_t i = 0; chosenSeat[i] != '\0'; i++) {
        chosenSeat[i] = (char)toupper((unsigned char)chosenSeat[i]);
    }

    if (isSeatReserved(resList, resCount, buses[idx].id, depDate, chosenSeat)) {
        printf("Seat %s is already booked on %s!\n", chosenSeat, depDate);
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
    snprintf(r.userEmail, sizeof(r.userEmail), "%s", userEmail);
    r.transportId = buses[idx].id;
    snprintf(r.transportName, sizeof(r.transportName), "%s", buses[idx].name);
    snprintf(r.route, sizeof(r.route), "%s", buses[idx].route);
    snprintf(r.departureDate, sizeof(r.departureDate), "%s", depDate);
    snprintf(r.departureTime, sizeof(r.departureTime), "%s", buses[idx].departureTime);
    snprintf(r.seatCode, sizeof(r.seatCode), "%s", chosenSeat);

    char pName[50];
    readLine("Enter Passenger Name (Enter for current user): ", pName, sizeof(pName));
    sanitizeField(pName);
    if (pName[0] == '\0') {
        snprintf(r.passengerName, sizeof(r.passengerName), "%s", userName);
    } else {
        snprintf(r.passengerName, sizeof(r.passengerName), "%s", pName);
    }

    readLine("Enter Contact Number: ", r.contact, sizeof(r.contact));
    sanitizeField(r.contact);
    r.fare = buses[idx].fare;

    int payOpt;
    printf("\nSelect Payment Method:\n1. Debit / Credit Card\n2. bKash Wallet (*247#)\nEnter choice: ");
    if (!readInt(&payOpt)) {
        payOpt = 1;
    }

    if (payOpt == 2) {
        char ref[50];
        printf("Instruction: Dial *247# -> Send Money -> Amount: %.2f\n", r.fare);
        readLine("Enter Reference / Txn ID: ", ref, sizeof(ref));
        snprintf(r.paymentMethod, sizeof(r.paymentMethod), "bKash");
    } else {
        char cardRef[50];
        readLine("Enter Card Number / Ref: ", cardRef, sizeof(cardRef));
        snprintf(r.paymentMethod, sizeof(r.paymentMethod), "Card");
    }

    snprintf(r.status, sizeof(r.status), "RESERVED");

    if (resCount < MAX_RESERVATIONS) {
        resList[resCount++] = r;
        if (buses[idx].availableSeats > 0) {
            buses[idx].availableSeats--;
        }
        if (saveReservations(resList, resCount) && saveTransports(buses, busCount)) {
            printf("\nReservation Successful!\n");
            printf("Reservation ID : %d\n", r.reservationId);
            printf("Passenger      : %s\n", r.passengerName);
            printf("Bus & Route    : %s (%s)\n", r.transportName, r.route);
            printf("Date & Seat    : %s | Seat %s\n", r.departureDate, r.seatCode);
            printf("Fare & Payment : %.2f (%s)\n", r.fare, r.paymentMethod);
        }
    }
}

static void viewMyReservations(const char *userEmail) {
    Reservation list[MAX_RESERVATIONS];
    int count = loadReservations(list, MAX_RESERVATIONS);
    int found = 0;

    printf("\n--- MY RESERVATIONS (%s) ---\n", userEmail);
    for (int i = 0; i < count; i++) {
        if (strcmp(list[i].userEmail, userEmail) == 0) {
            found = 1;
            printf("ResID: %d | Bus: %s | Route: %s | Date: %s | Seat: %s | Fare: %.2f | Pay: %s | Status: %s\n",
                   list[i].reservationId, list[i].transportName, list[i].route,
                   list[i].departureDate, list[i].seatCode, list[i].fare,
                   list[i].paymentMethod, list[i].status);
        }
    }

    if (!found) {
        printf("You have no reservations yet.\n");
    }
}

static void cancelReservation(const char *userEmail) {
    Reservation list[MAX_RESERVATIONS];
    int count = loadReservations(list, MAX_RESERVATIONS);
    if (count == 0) {
        printf("No reservations found.\n");
        return;
    }

    viewMyReservations(userEmail);

    int rid;
    printf("\nEnter Reservation ID to cancel: ");
    if (!readInt(&rid)) {
        printf("Invalid Reservation ID!\n");
        return;
    }

    for (int i = 0; i < count; i++) {
        if (list[i].reservationId == rid && strcmp(list[i].userEmail, userEmail) == 0) {
            if (strcmp(list[i].status, "CANCELLED") == 0) {
                printf("This reservation is already cancelled!\n");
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
            printf("Reservation ID %d cancelled successfully!\n", rid);
            return;
        }
    }

    printf("Reservation ID %d not found under your account!\n", rid);
}

static void ticketReservationPanel(const char *userEmail, const char *userName) {
    int opt;
    do {
        printf("\n--- TICKET RESERVATION PANEL ---\n");
        printf("1. Book Reservation\n");
        printf("2. View My Reservations\n");
        printf("3. Cancel Reservation\n");
        printf("0. Back to User Panel\n");
        printf("Enter choice: ");

        if (!readInt(&opt)) {
            printf("Invalid input!\n");
            opt = -1;
            continue;
        }

        switch (opt) {
            case 1:
                bookReservation(userEmail, userName);
                break;
            case 2:
                viewMyReservations(userEmail);
                break;
            case 3:
                cancelReservation(userEmail);
                break;
            case 0:
                break;
            default:
                printf("Invalid choice!\n");
        }
    } while (opt != 0);
}

static void trackTransportPanel(void) {
    Transport list[MAX_TRANSPORTS];
    int count = loadTransports(list, MAX_TRANSPORTS);

    printf("\n--- TRACK TRANSPORT ---\n");
    if (count == 0) {
        printf("No transport records available to track.\n");
        return;
    }

    int tid;
    printf("Enter Transport ID to check status: ");
    if (!readInt(&tid)) {
        printf("Invalid ID!\n");
        return;
    }

    for (int i = 0; i < count; i++) {
        if (list[i].id == tid) {
            printf("Bus Name  : %s\n", list[i].name);
            printf("Route     : %s\n", list[i].route);
            printf("Schedule  : %s - %s\n", list[i].departureTime, list[i].arrivalTime);
            printf("Driver    : %s\n", list[i].driverName);
            printf("Status    : Scheduled / Active (GPS live tracking module coming soon)\n");
            return;
        }
    }

    printf("Transport ID %d not found!\n", tid);
}

static void helpDeskPanel(const char *userEmail) {
    int opt;
    do {
        printf("\n--- HELP DESK ---\n");
        printf("1. FAQ\n");
        printf("2. About Us\n");
        printf("3. Submit a Complaint\n");
        printf("0. Back to User Panel\n");
        printf("Enter choice: ");

        if (!readInt(&opt)) {
            printf("Invalid input!\n");
            opt = -1;
            continue;
        }

        if (opt == 1) {
            printf("\n[FAQ]\n");
            printf("- How do I book a seat? Choose option 4 -> Book Reservation -> Select Transport, Date & Seat.\n");
            printf("- Can I cancel a ticket? Yes, choose option 4 -> Cancel Reservation and enter your Reservation ID.\n");
        } else if (opt == 2) {
            printf("\n[About Us]\n");
            printf("- Transport Management System helps passengers check operators, routes, schedules and book seats.\n");
        } else if (opt == 3) {
            char msg[200];
            readLine("Write your complaint/feedback: ", msg, sizeof(msg));
            sanitizeField(msg);
            if (msg[0] != '\0') {
                FILE *fp = fopen(COMPLAINTS_FILE, "a");
                if (fp != NULL) {
                    fprintf(fp, "%s,%s\n", userEmail, msg);
                    fclose(fp);
                    printf("Thank you! Your complaint has been recorded.\n");
                }
            }
        } else if (opt != 0) {
            printf("Invalid choice!\n");
        }
    } while (opt != 0);
}

static void userDashboard(const char *userEmail, const char *userName) {
    int choice;

    do {
        printf("\n========================================\n");
        printf("     USER PANEL (Current User: %s)\n", userName);
        printf("========================================\n");
        printf("1. Available Operators\n");
        printf("2. Available Routes\n");
        printf("3. Route Details with Schedule\n");
        printf("4. Ticket Reservation\n");
        printf("5. Track Transport\n");
        printf("6. Help Desk\n");
        printf("0. Logout\n");
        printf("Enter choice: ");

        if (!readInt(&choice)) {
            printf("Invalid input!\n");
            choice = -1;
            continue;
        }

        switch (choice) {
            case 1:
                showAvailableOperators();
                break;
            case 2:
                showAvailableRoutes();
                break;
            case 3:
                showRouteDetailsWithSchedule();
                break;
            case 4:
                ticketReservationPanel(userEmail, userName);
                break;
            case 5:
                trackTransportPanel();
                break;
            case 6:
                helpDeskPanel(userEmail);
                break;
            case 0:
                printf("User Logout Successful!\n");
                break;
            default:
                printf("Invalid choice!\n");
        }
    } while (choice != 0);
}

int main(void) {
    ensureSampleTransportsIfEmpty();

    while (1) {
        int mainOpt;
        printf("\n====================================\n");
        printf("       TRANSPORT USER ACCESS\n");
        printf("====================================\n");
        printf("1. User Registration\n");
        printf("2. User Login\n");
        printf("0. Exit\n");
        printf("Enter choice: ");

        if (!readInt(&mainOpt)) {
            printf("Invalid input!\n");
            continue;
        }

        if (mainOpt == 1) {
            userRegistration();
        } else if (mainOpt == 2) {
            char loggedName[50] = "";
            char loggedEmail[100] = "";
            if (userLogin(loggedName, sizeof(loggedName), loggedEmail, sizeof(loggedEmail))) {
                userDashboard(loggedEmail, loggedName);
            }
        } else if (mainOpt == 0) {
            printf("Thank you for using Transport Management System!\n");
            return 0;
        } else {
            printf("Invalid choice!\n");
        }
    }
}
