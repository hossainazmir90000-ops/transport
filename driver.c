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

#define DRIVERS_FILE "tms_drivers.csv"
#define TRANSPORTS_FILE "tms_transports.csv"

typedef struct {
    char name[50];
    char email[100];
    char phone[25];
    char licenseNo[40];
    char password[50];
} Driver;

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

static int parseDriverLine(char *line, Driver *d) {
    line[strcspn(line, "\r\n")] = '\0';
    if (line[0] == '\0') {
        return 0;
    }

    char *nameTok = strtok(line, ",");
    char *emailTok = strtok(NULL, ",");
    char *phoneTok = strtok(NULL, ",");
    char *licTok = strtok(NULL, ",");
    char *passTok = strtok(NULL, ",");
    char *extraTok = strtok(NULL, ",");

    if (!nameTok || !emailTok || !phoneTok || !licTok || !passTok || extraTok != NULL) {
        return 0;
    }

    snprintf(d->name, sizeof(d->name), "%s", nameTok);
    snprintf(d->email, sizeof(d->email), "%s", emailTok);
    snprintf(d->phone, sizeof(d->phone), "%s", phoneTok);
    snprintf(d->licenseNo, sizeof(d->licenseNo), "%s", licTok);
    snprintf(d->password, sizeof(d->password), "%s", passTok);
    return 1;
}

static int driverEmailExists(const char *email) {
    FILE *fp = fopen(DRIVERS_FILE, "r");
    if (!fp) {
        return 0;
    }

    char line[320];
    Driver d;
    while (fgets(line, sizeof(line), fp) != NULL) {
        if (parseDriverLine(line, &d) && strcmp(d.email, email) == 0) {
            fclose(fp);
            return 1;
        }
    }

    fclose(fp);
    return 0;
}

static void driverRegistration(void) {
    Driver d;
    char confirm[50];

    printf("\n====================================\n");
    printf("        DRIVER REGISTRATION\n");
    printf("====================================\n");
    readLine("Enter Full Name: ", d.name, sizeof(d.name));
    sanitizeField(d.name);

    readLine("Enter Email: ", d.email, sizeof(d.email));
    sanitizeField(d.email);

    readLine("Enter Phone Number: ", d.phone, sizeof(d.phone));
    sanitizeField(d.phone);

    readLine("Enter Driving License No: ", d.licenseNo, sizeof(d.licenseNo));
    sanitizeField(d.licenseNo);

    if (d.name[0] == '\0' || d.email[0] == '\0' || d.licenseNo[0] == '\0') {
        printf("Name, email, and license number are required!\n");
        return;
    }

    if (driverEmailExists(d.email)) {
        printf("\nA driver with this email already exists!\n");
        return;
    }

    inputPasswordHidden(d.password, sizeof(d.password));
    printf("Confirm ");
    inputPasswordHidden(confirm, sizeof(confirm));

    if (strcmp(d.password, confirm) != 0) {
        printf("\nPassword does not match!\n");
        memset(d.password, 0, sizeof(d.password));
        memset(confirm, 0, sizeof(confirm));
        return;
    }
    memset(confirm, 0, sizeof(confirm));

    FILE *fp = fopen(DRIVERS_FILE, "a");
    if (!fp) {
        printf("Unable to open %s\n", DRIVERS_FILE);
        return;
    }

    fprintf(fp, "%s,%s,%s,%s,%s\n", d.name, d.email, d.phone, d.licenseNo, d.password);
    fclose(fp);
    memset(d.password, 0, sizeof(d.password));

    printf("\nDriver Registration Successful!\n");
}

static int driverLogin(Driver *loggedOut) {
    while (1) {
        char email[100];
        char password[50];

        printf("\n====================================\n");
        printf("            DRIVER LOGIN\n");
        printf("====================================\n");
        readLine("Enter Email: ", email, sizeof(email));
        inputPasswordHidden(password, sizeof(password));

        FILE *fp = fopen(DRIVERS_FILE, "r");
        if (!fp) {
            printf("\nNo registered driver found! Please register first.\n");
            memset(password, 0, sizeof(password));
            return 0;
        }

        char line[320];
        Driver d;
        int authenticated = 0;

        while (fgets(line, sizeof(line), fp) != NULL) {
            if (parseDriverLine(line, &d) &&
                strcmp(d.email, email) == 0 &&
                strcmp(d.password, password) == 0) {
                authenticated = 1;
                if (loggedOut != NULL) {
                    *loggedOut = d;
                    memset(loggedOut->password, 0, sizeof(loggedOut->password));
                }
                break;
            }
        }

        fclose(fp);
        memset(password, 0, sizeof(password));

        if (authenticated) {
            printf("\nLogin Successful! Welcome, %s.\n", d.name);
            return 1;
        }

        printf("\nInvalid Driver Email or Password!\n");
        if (readYesNo("Try logging in again? (Y/N): ") == 'N') {
            return 0;
        }
    }
}

static void showAssignedTrips(const char *driverName) {
    FILE *fp = fopen(TRANSPORTS_FILE, "r");
    printf("\n--- ASSIGNED TRIPS & SCHEDULES ---\n");
    if (!fp) {
        printf("No transport schedule file found.\n");
        return;
    }

    char line[400];
    int matched = 0;

    while (fgets(line, sizeof(line), fp) != NULL) {
        line[strcspn(line, "\r\n")] = '\0';
        if (line[0] == '\0') {
            continue;
        }

        int id, totalSeats, availSeats;
        char name[50], route[80], dep[25], arr[25], drv[50];
        double fare;

        if (sscanf(line, "%d,%49[^,],%79[^,],%24[^,],%24[^,],%lf,%49[^,],%d,%d",
                   &id, name, route, dep, arr, &fare, drv, &totalSeats, &availSeats) == 9) {
            if (strcmp(drv, driverName) == 0) {
                printf("ID: %d | Bus: %s | Route: %s | Dep: %s | Arr: %s | Seats: %d/%d\n",
                       id, name, route, dep, arr, availSeats, totalSeats);
                matched++;
            }
        }
    }

    fclose(fp);
    if (matched == 0) {
        printf("No trips currently assigned to %s.\n", driverName);
    }
}

static void driverDashboard(const Driver *driver) {
    int choice;
    char dutyStatus[30] = "Off Duty";

    do {
        printf("\n========================================\n");
        printf(" DRIVER PANEL (%s | %s)\n", driver->name, dutyStatus);
        printf("========================================\n");
        printf("1. View Driver Profile & License\n");
        printf("2. View Assigned Trips\n");
        printf("3. Toggle Duty Status (On Duty / Off Duty)\n");
        printf("0. Logout\n");
        printf("Enter choice: ");

        if (!readInt(&choice)) {
            printf("Invalid input!\n");
            choice = -1;
            continue;
        }

        switch (choice) {
            case 1:
                printf("\n--- DRIVER PROFILE ---\n");
                printf("Name       : %s\n", driver->name);
                printf("Email      : %s\n", driver->email);
                printf("Phone      : %s\n", driver->phone);
                printf("License No : %s\n", driver->licenseNo);
                printf("Status     : %s\n", dutyStatus);
                break;
            case 2:
                showAssignedTrips(driver->name);
                break;
            case 3:
                if (strcmp(dutyStatus, "Off Duty") == 0) {
                    snprintf(dutyStatus, sizeof(dutyStatus), "On Duty");
                } else {
                    snprintf(dutyStatus, sizeof(dutyStatus), "Off Duty");
                }
                printf("Duty status updated to: %s\n", dutyStatus);
                break;
            case 0:
                printf("Driver Logout Successful!\n");
                break;
            default:
                printf("Invalid choice!\n");
        }
    } while (choice != 0);
}

int main(void) {
    int choice;

    while (1) {
        printf("\n====================================\n");
        printf("        DRIVER ACCESS PORTAL\n");
        printf("====================================\n");
        printf("1. Driver Registration\n");
        printf("2. Driver Login\n");
        printf("0. Exit\n");
        printf("Enter choice: ");

        if (!readInt(&choice)) {
            printf("Invalid input!\n");
            continue;
        }

        switch (choice) {
            case 1:
                driverRegistration();
                break;
            case 2: {
                Driver loggedDriver;
                if (driverLogin(&loggedDriver)) {
                    driverDashboard(&loggedDriver);
                }
                break;
            }
            case 0:
                printf("Thank you!\n");
                return 0;
            default:
                printf("Invalid choice!\n");
        }
    }
}
