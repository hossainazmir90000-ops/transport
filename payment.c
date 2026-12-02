#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define TRANSPORT_FILE "tms_transports.csv"
#define RESERVATIONS_FILE "tms_reservations.csv"
#define PAYMENTS_FILE "tms_payments.csv"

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
    int reservationId;
    int transportId;
    char transportName[50];
    char route[80];
    char departureDate[25];
    char seatCode[10];
    char passengerName[50];
    char contact[25];
    double fare;
    char paymentMethod[25];
    char txnId[50];
    char paymentStatus[20];
    char bookingStatus[20];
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

static char *nextCsvToken(char **cursor) {
    if (*cursor == NULL) {
        return NULL;
    }
    char *start = *cursor;
    char *comma = strchr(start, ',');
    if (comma != NULL) {
        *comma = '\0';
        *cursor = comma + 1;
    } else {
        *cursor = NULL;
    }
    return start;
}

static int parseReservationLine(char *line, Reservation *r) {
    line[strcspn(line, "\r\n")] = '\0';
    if (line[0] == '\0') {
        return 0;
    }

    char *cursor = line;
    char *t1 = nextCsvToken(&cursor);
    char *t2 = nextCsvToken(&cursor);
    char *t3 = nextCsvToken(&cursor);
    char *t4 = nextCsvToken(&cursor);
    char *t5 = nextCsvToken(&cursor);
    char *t6 = nextCsvToken(&cursor);
    char *t7 = nextCsvToken(&cursor);
    char *t8 = nextCsvToken(&cursor);
    char *t9 = nextCsvToken(&cursor);
    char *t10 = nextCsvToken(&cursor);
    char *t11 = nextCsvToken(&cursor);
    char *t12 = nextCsvToken(&cursor);
    char *t13 = nextCsvToken(&cursor);

    if (!t1 || !t2 || !t3 || !t4 || !t5 || !t6 || !t7 || !t8 || !t9 || !t10 || !t11 || !t12 || !t13) {
        return 0;
    }

    r->reservationId = atoi(t1);
    r->transportId = atoi(t2);
    snprintf(r->transportName, sizeof(r->transportName), "%s", t3[0] ? t3 : "N/A");
    snprintf(r->route, sizeof(r->route), "%s", t4[0] ? t4 : "N/A");
    snprintf(r->departureDate, sizeof(r->departureDate), "%s", t5[0] ? t5 : "N/A");
    snprintf(r->seatCode, sizeof(r->seatCode), "%s", t6[0] ? t6 : "N/A");
    snprintf(r->passengerName, sizeof(r->passengerName), "%s", t7[0] ? t7 : "N/A");
    snprintf(r->contact, sizeof(r->contact), "%s", t8[0] ? t8 : "N/A");
    r->fare = atof(t9);
    snprintf(r->paymentMethod, sizeof(r->paymentMethod), "%s", t10[0] ? t10 : "N/A");
    snprintf(r->txnId, sizeof(r->txnId), "%s", t11[0] ? t11 : "N/A");
    snprintf(r->paymentStatus, sizeof(r->paymentStatus), "%s", t12[0] ? t12 : "PENDING");
    snprintf(r->bookingStatus, sizeof(r->bookingStatus), "%s", t13[0] ? t13 : "RESERVED");

    return (r->reservationId > 0);
}

static int loadReservations(Reservation *list, int maxCount) {
    FILE *fp = fopen(RESERVATIONS_FILE, "r");
    if (!fp) {
        return 0;
    }

    char line[600];
    int count = 0;
    while (count < maxCount && fgets(line, sizeof(line), fp) != NULL) {
        Reservation r;
        if (parseReservationLine(line, &r)) {
            list[count++] = r;
        }
    }
    fclose(fp);
    return count;
}

static int saveReservations(const Reservation *list, int count) {
    FILE *fp = fopen(RESERVATIONS_FILE, "w");
    if (!fp) {
        return 0;
    }
    for (int i = 0; i < count; i++) {
        fprintf(fp, "%d,%d,%s,%s,%s,%s,%s,%s,%.2f,%s,%s,%s,%s\n",
                list[i].reservationId,
                list[i].transportId,
                list[i].transportName[0] ? list[i].transportName : "N/A",
                list[i].route[0] ? list[i].route : "N/A",
                list[i].departureDate[0] ? list[i].departureDate : "N/A",
                list[i].seatCode[0] ? list[i].seatCode : "N/A",
                list[i].passengerName[0] ? list[i].passengerName : "N/A",
                list[i].contact[0] ? list[i].contact : "N/A",
                list[i].fare,
                list[i].paymentMethod[0] ? list[i].paymentMethod : "N/A",
                list[i].txnId[0] ? list[i].txnId : "N/A",
                list[i].paymentStatus[0] ? list[i].paymentStatus : "PENDING",
                list[i].bookingStatus[0] ? list[i].bookingStatus : "RESERVED");
    }
    fclose(fp);
    return 1;
}

static void logPaymentRecord(int reservationId, const char *passengerName, double amount,
                             const char *method, const char *txnId, const char *status) {
    FILE *fp = fopen(PAYMENTS_FILE, "a");
    if (fp != NULL) {
        fprintf(fp, "%d,%s,%.2f,%s,%s,%s\n",
                reservationId,
                passengerName[0] ? passengerName : "N/A",
                amount,
                method[0] ? method : "N/A",
                txnId[0] ? txnId : "N/A",
                status[0] ? status : "PAID");
        fclose(fp);
    }
}

static int processPaymentGateway(int reservationId, const char *passengerName, double amount,
                                 char *methodOut, size_t methodSize,
                                 char *txnOut, size_t txnSize,
                                 char *statusOut, size_t statusSize) {
    int choice;
    printf("\n============================================\n");
    printf("              PAYMENT GATEWAY\n");
    printf("============================================\n");
    printf("Reservation ID : #%d\n", reservationId);
    printf("Passenger Name : %s\n", passengerName);
    printf("Payable Amount : %.2f BDT\n", amount);
    printf("--------------------------------------------\n");
    printf("1. bKash Wallet\n");
    printf("2. Nagad Wallet\n");
    printf("3. Debit / Credit Card\n");
    printf("0. Cancel Payment\n");
    printf("Select Payment Method: ");

    if (!readInt(&choice)) {
        printf("Invalid input! Please enter a valid number.\n");
        return 0;
    }

    char refInput[60];
    if (choice == 1) {
        snprintf(methodOut, methodSize, "bKash");
        printf("\n[bKash Payment Instructions]\n");
        printf("1. Dial *247# or open bKash App\n");
        printf("2. Send Money / Payment to Merchant: 01700-000000\n");
        printf("3. Amount: %.2f BDT\n", amount);
        readLine("Enter Sender bKash No / Reference: ", refInput, sizeof(refInput));
        sanitizeField(refInput);
        readLine("Enter bKash Transaction ID (TrxID): ", txnOut, txnSize);
        sanitizeField(txnOut);
        if (txnOut[0] == '\0') {
            snprintf(txnOut, txnSize, "BKASH-%s", refInput[0] ? refInput : "TXN001");
        }
        snprintf(statusOut, statusSize, "PAID");
    } else if (choice == 2) {
        snprintf(methodOut, methodSize, "Nagad");
        printf("\n[Nagad Payment Instructions]\n");
        printf("1. Dial *167# or open Nagad App\n");
        printf("2. Send Money / Payment to Merchant: 01800-000000\n");
        printf("3. Amount: %.2f BDT\n", amount);
        readLine("Enter Sender Nagad No / Reference: ", refInput, sizeof(refInput));
        sanitizeField(refInput);
        readLine("Enter Nagad Transaction ID: ", txnOut, txnSize);
        sanitizeField(txnOut);
        if (txnOut[0] == '\0') {
            snprintf(txnOut, txnSize, "NAGAD-%s", refInput[0] ? refInput : "TXN001");
        }
        snprintf(statusOut, statusSize, "PAID");
    } else if (choice == 3) {
        snprintf(methodOut, methodSize, "Card");
        char cardLast4[10];
        printf("\n[Card Payment Gateway]\n");
        readLine("Enter Card Last 4 Digits: ", cardLast4, sizeof(cardLast4));
        sanitizeField(cardLast4);
        readLine("Enter Bank Approval / Reference Code: ", refInput, sizeof(refInput));
        sanitizeField(refInput);
        snprintf(txnOut, txnSize, "CARD-%s-%s",
                 cardLast4[0] ? cardLast4 : "0000",
                 refInput[0] ? refInput : "AUTH");
        snprintf(statusOut, statusSize, "PAID");
    } else if (choice == 0) {
        printf("Payment cancelled by user.\n");
        return 0;
    } else {
        printf("Invalid payment option!\n");
        return 0;
    }

    printf("\nPayment Processed Successfully!\n");
    printf("Method: %s | Txn/Ref: %s | Status: %s\n", methodOut, txnOut, statusOut);
    logPaymentRecord(reservationId, passengerName, amount, methodOut, txnOut, statusOut);
    return 1;
}

static int isSeatReserved(const Reservation *list, int count, int transportId,
                          const char *date, const char *seat) {
    for (int i = 0; i < count; i++) {
        if (list[i].transportId == transportId &&
            strcmp(list[i].departureDate, date) == 0 &&
            strcmp(list[i].seatCode, seat) == 0 &&
            strcmp(list[i].bookingStatus, "RESERVED") == 0) {
            return 1;
        }
    }
    return 0;
}

static void bookAndPayTicket(void) {
    Transport buses[MAX_TRANSPORTS];
    int busCount = loadTransports(buses, MAX_TRANSPORTS);
    if (busCount == 0) {
        printf("No buses available.\n");
        return;
    }

    printf("\n--- AVAILABLE BUSES ---\n");
    for (int i = 0; i < busCount; i++) {
        printf("ID: %d | %s | Route: %s | Time: %s | Fare: %.2f | Seats Left: %d/%d\n",
               buses[i].id, buses[i].name, buses[i].route, buses[i].departureTime,
               buses[i].fare, buses[i].availableSeats, buses[i].totalSeats);
    }

    int tid;
    printf("\nEnter Transport ID: ");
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

    Reservation resList[MAX_RESERVATIONS];
    int resCount = loadReservations(resList, MAX_RESERVATIONS);
    if (resCount >= MAX_RESERVATIONS) {
        printf("Reservation storage full!\n");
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

    readLine("Enter Departure Date (e.g. 2026-12-05): ", r.departureDate, sizeof(r.departureDate));
    sanitizeField(r.departureDate);
    if (r.departureDate[0] == '\0') {
        snprintf(r.departureDate, sizeof(r.departureDate), "2026-12-05");
    }

    readLine("Enter Seat Code (e.g. A1): ", r.seatCode, sizeof(r.seatCode));
    sanitizeField(r.seatCode);
    for (size_t i = 0; r.seatCode[i] != '\0'; i++) {
        r.seatCode[i] = (char)toupper((unsigned char)r.seatCode[i]);
    }
    if (r.seatCode[0] == '\0') {
        snprintf(r.seatCode, sizeof(r.seatCode), "A1");
    }

    if (isSeatReserved(resList, resCount, buses[idx].id, r.departureDate, r.seatCode)) {
        printf("Seat %s is already reserved on %s!\n", r.seatCode, r.departureDate);
        return;
    }

    readLine("Enter Passenger Name: ", r.passengerName, sizeof(r.passengerName));
    sanitizeField(r.passengerName);
    if (r.passengerName[0] == '\0') {
        snprintf(r.passengerName, sizeof(r.passengerName), "Guest Passenger");
    }

    readLine("Enter Contact Number: ", r.contact, sizeof(r.contact));
    sanitizeField(r.contact);
    if (r.contact[0] == '\0') {
        snprintf(r.contact, sizeof(r.contact), "N/A");
    }

    r.fare = buses[idx].fare;

    int paid = processPaymentGateway(r.reservationId, r.passengerName, r.fare,
                                     r.paymentMethod, sizeof(r.paymentMethod),
                                     r.txnId, sizeof(r.txnId),
                                     r.paymentStatus, sizeof(r.paymentStatus));
    if (!paid) {
        printf("Reservation not completed because payment was cancelled/failed.\n");
        return;
    }

    snprintf(r.bookingStatus, sizeof(r.bookingStatus), "RESERVED");
    resList[resCount++] = r;

    if (buses[idx].availableSeats > 0) {
        buses[idx].availableSeats--;
    }

    if (saveReservations(resList, resCount) && saveTransports(buses, busCount)) {
        printf("\nTicket Reserved & Paid Successfully! Reservation ID: #%d\n", r.reservationId);
    }
}

static void printReceipt(const Reservation *r) {
    printf("\n============================================\n");
    printf("              PAYMENT RECEIPT\n");
    printf("============================================\n");
    printf("Reservation ID : #%d\n", r->reservationId);
    printf("Passenger Name : %s\n", r->passengerName);
    printf("Contact No     : %s\n", r->contact);
    printf("Transport      : %s (ID: %d)\n", r->transportName, r->transportId);
    printf("Route          : %s\n", r->route);
    printf("Departure Date : %s\n", r->departureDate);
    printf("Seat Code      : %s\n", r->seatCode);
    printf("Paid Amount    : %.2f BDT\n", r->fare);
    printf("Payment Method : %s\n", r->paymentMethod);
    printf("Txn / Ref ID   : %s\n", r->txnId);
    printf("Payment Status : %s\n", r->paymentStatus);
    printf("Booking Status : %s\n", r->bookingStatus);
    printf("============================================\n");
}

static void verifyPaymentStatus(void) {
    Reservation resList[MAX_RESERVATIONS];
    int count = loadReservations(resList, MAX_RESERVATIONS);
    if (count == 0) {
        printf("\nNo reservations found! Please book a ticket first.\n");
        return;
    }

    printf("\n--- SAVED RESERVATIONS ---\n");
    for (int i = 0; i < count; i++) {
        printf("ID: #%d | Passenger: %s | Seat: %s | Amount: %.2f | Status: %s\n",
               resList[i].reservationId, resList[i].passengerName,
               resList[i].seatCode, resList[i].fare, resList[i].paymentStatus);
    }

    int rid;
    printf("\nEnter Reservation ID to view receipt (e.g. 1001): ");
    if (!readInt(&rid)) {
        printf("Invalid input! Please enter a numeric Reservation ID.\n");
        return;
    }

    for (int i = 0; i < count; i++) {
        if (resList[i].reservationId == rid) {
            printReceipt(&resList[i]);
            return;
        }
    }

    printf("Reservation ID #%d not found!\n", rid);
}

int main(void) {
    ensureDefaultTransportsIfEmpty();

    while (1) {
        int choice;
        printf("\n====================================\n");
        printf("     PAYMENT & RESERVATION MENU\n");
        printf("====================================\n");
        printf("1. Book Ticket & Pay\n");
        printf("2. Verify Payment / View Receipt\n");
        printf("0. Exit\n");
        printf("Enter choice: ");

        if (!readInt(&choice)) {
            printf("Invalid input! Please enter 1, 2, or 0.\n");
            continue;
        }

        if (choice == 1) {
            bookAndPayTicket();
        } else if (choice == 2) {
            verifyPaymentStatus();
        } else if (choice == 0) {
            printf("Thank you!\n");
            return 0;
        } else {
            printf("Invalid choice! Please select 1, 2, or 0.\n");
        }
    }
}