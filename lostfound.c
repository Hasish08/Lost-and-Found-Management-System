/*
 * LOST AND FOUND MANAGEMENT SYSTEM
 * Complete C source file
 * Standard: C99
 *
 * Features:
 * - Report lost and found items
 * - Display, search, view, update and delete records
 * - Resolve records
 * - Detect possible lost/found matches
 * - Display statistics
 * - Save and load records using a binary file
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define DATA_FILE "lostfound.dat"
#define INITIAL_CAPACITY 4

union Contact {
    char phone[16];
    char email[40];
};

struct Item {
    int id;
    char type;                  /* L = Lost, F = Found */
    char name[40];
    char description[80];
    char location[40];
    char date[11];              /* DD-MM-YYYY */
    char reporter[40];
    char contactType;           /* P = Phone, E = Email */
    union Contact contact;
    int status;                 /* 0 = Open, 1 = Resolved */
};

struct Item *items = NULL;
int count = 0;
int capacity = 0;

/* Function declarations */
void readLine(const char *prompt, char *buffer, int size);
int readInt(const char *prompt, int min, int max);
int isLeap(int year);
int validDate(const char *date);
void readDate(char *date);
int onlyDigits(const char *text);
void readContact(struct Item *item);
int containsIgnoreCase(const char *text, const char *key);
int generateId(void);
int ensureCapacity(void);
struct Item *findById(int id);
void loadData(void);
void saveData(void);
void printHeader(void);
void printRow(const struct Item *item);
void printDetails(const struct Item *item);
void addItem(char type);
void displayAll(void);
void searchItems(void);
void viewDetails(void);
void updateItem(void);
void deleteItem(void);
void resolveItem(void);
void matchItems(void);
int countOpen(int index);
void statistics(void);
void menu(void);

/* Read a non-empty line safely */
void readLine(const char *prompt, char *buffer, int size)
{
    size_t length;

    while (1) {
        printf("%s", prompt);

        if (fgets(buffer, size, stdin) == NULL) {
            printf("\nInput ended.\n");
            exit(0);
        }

        length = strlen(buffer);
        if (length > 0 && buffer[length - 1] == '\n') {
            buffer[length - 1] = '\0';
        } else {
            int ch;
            while ((ch = getchar()) != '\n' && ch != EOF) {
                /* Discard excess characters. */
            }
        }

        if (buffer[0] != '\0') {
            return;
        }

        printf("Input cannot be empty. Try again.\n");
    }
}

/* Read and validate an integer within a range */
int readInt(const char *prompt, int min, int max)
{
    char line[64];
    char extra;
    int value;

    while (1) {
        printf("%s", prompt);

        if (fgets(line, sizeof(line), stdin) == NULL) {
            printf("\nInput ended.\n");
            exit(0);
        }

        if (sscanf(line, " %d %c", &value, &extra) == 1 &&
            value >= min && value <= max) {
            return value;
        }

        printf("Invalid input. Enter a number between %d and %d.\n",
               min, max);
    }
}

/* Check Gregorian leap year */
int isLeap(int year)
{
    return (year % 400 == 0) || (year % 4 == 0 && year % 100 != 0);
}

/* Validate date in DD-MM-YYYY format */
int validDate(const char *date)
{
    int day, month, year;
    int daysInMonth[] = {
        31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31
    };
    int i;

    if (strlen(date) != 10 || date[2] != '-' || date[5] != '-') {
        return 0;
    }

    for (i = 0; i < 10; i++) {
        if (i != 2 && i != 5 && !isdigit((unsigned char)date[i])) {
            return 0;
        }
    }

    day = (date[0] - '0') * 10 + (date[1] - '0');
    month = (date[3] - '0') * 10 + (date[4] - '0');
    year = (date[6] - '0') * 1000 + (date[7] - '0') * 100 +
           (date[8] - '0') * 10 + (date[9] - '0');

    if (year < 2000 || year > 2100 || month < 1 || month > 12) {
        return 0;
    }

    if (isLeap(year)) {
        daysInMonth[1] = 29;
    }

    return day >= 1 && day <= daysInMonth[month - 1];
}

/* Read a valid date */
void readDate(char *date)
{
    while (1) {
        readLine("Date (DD-MM-YYYY): ", date, 11);
        if (validDate(date)) {
            return;
        }
        printf("Invalid date. Use DD-MM-YYYY (year 2000 to 2100).\n");
    }
}

/* Check whether a string contains only digits */
int onlyDigits(const char *text)
{
    const unsigned char *p = (const unsigned char *)text;

    if (*p == '\0') {
        return 0;
    }

    while (*p) {
        if (!isdigit(*p)) {
            return 0;
        }
        p++;
    }
    return 1;
}

/* Read either a phone number or an email address */
void readContact(struct Item *item)
{
    char choice;
    char input[80];

    while (1) {
        readLine("Contact type (P = Phone, E = Email): ", input,
                 (int)sizeof(input));
        choice = (char)toupper((unsigned char)input[0]);

        if (input[1] == '\0' && (choice == 'P' || choice == 'E')) {
            break;
        }
        printf("Choose P or E.\n");
    }

    item->contactType = choice;

    if (choice == 'P') {
        while (1) {
            readLine("10-digit phone number: ", input, (int)sizeof(input));
            if (strlen(input) == 10 && onlyDigits(input)) {
                strcpy(item->contact.phone, input);
                return;
            }
            printf("Phone number must contain exactly 10 digits.\n");
        }
    } else {
        while (1) {
            readLine("Email address: ", input, (int)sizeof(input));
            if (strchr(input, '@') != NULL &&
                strrchr(input, '.') != NULL &&
                strchr(input, '@') < strrchr(input, '.')) {
                strncpy(item->contact.email, input,
                        sizeof(item->contact.email) - 1);
                item->contact.email[sizeof(item->contact.email) - 1] = '\0';
                return;
            }
            printf("Invalid email address.\n");
        }
    }
}

/* Case-insensitive substring search */
int containsIgnoreCase(const char *text, const char *key)
{
    size_t i, j;
    size_t textLength = strlen(text);
    size_t keyLength = strlen(key);

    if (keyLength == 0) {
        return 1;
    }

    if (keyLength > textLength) {
        return 0;
    }

    for (i = 0; i <= textLength - keyLength; i++) {
        for (j = 0; j < keyLength; j++) {
            if (tolower((unsigned char)text[i + j]) !=
                tolower((unsigned char)key[j])) {
                break;
            }
        }
        if (j == keyLength) {
            return 1;
        }
    }
    return 0;
}

/* Generate the next unique ID */
int generateId(void)
{
    static int nextId = 0;
    int i;

    if (nextId == 0) {
        for (i = 0; i < count; i++) {
            if (items[i].id > nextId) {
                nextId = items[i].id;
            }
        }
    }
    return ++nextId;
}

/* Increase dynamic-array capacity when required */
int ensureCapacity(void)
{
    struct Item *temporary;
    int newCapacity;

    if (count < capacity) {
        return 1;
    }

    newCapacity = (capacity == 0) ? INITIAL_CAPACITY : capacity * 2;
    temporary = (struct Item *)realloc(
        items, (size_t)newCapacity * sizeof(struct Item));

    if (temporary == NULL) {
        printf("Memory allocation failed.\n");
        return 0;
    }

    items = temporary;
    capacity = newCapacity;
    return 1;
}

/* Find a record by its ID */
struct Item *findById(int id)
{
    struct Item *p;

    for (p = items; p < items + count; p++) {
        if (p->id == id) {
            return p;
        }
    }
    return NULL;
}

/* Load saved records from the binary data file */
void loadData(void)
{
    FILE *file;
    struct Item item;

    file = fopen(DATA_FILE, "rb");
    if (file == NULL) {
        return;
    }

    while (fread(&item, sizeof(struct Item), 1, file) == 1) {
        if (!ensureCapacity()) {
            break;
        }
        items[count++] = item;
    }

    fclose(file);
}

/* Save all records to the binary data file */
void saveData(void)
{
    FILE *file;

    file = fopen(DATA_FILE, "wb");
    if (file == NULL) {
        printf("Unable to save data.\n");
        return;
    }

    if (count > 0) {
        fwrite(items, sizeof(struct Item), (size_t)count, file);
    }

    fclose(file);
}

/* Print table heading */
void printHeader(void)
{
    printf("\n%-5s %-7s %-20s %-18s %-12s %-10s\n",
           "ID", "Type", "Item", "Location", "Date", "Status");
    printf("----------------------------------------------------------------"
           "----------------\n");
}

/* Print one record in table format */
void printRow(const struct Item *item)
{
    printf("%-5d %-7s %-20.20s %-18.18s %-12s %-10s\n",
           item->id,
           item->type == 'L' ? "Lost" : "Found",
           item->name,
           item->location,
           item->date,
           item->status ? "Resolved" : "Open");
}

/* Display all fields of a record */
void printDetails(const struct Item *item)
{
    printf("\nID          : %d\n", item->id);
    printf("Type        : %s\n", item->type == 'L' ? "Lost" : "Found");
    printf("Item name   : %s\n", item->name);
    printf("Description : %s\n", item->description);
    printf("Location    : %s\n", item->location);
    printf("Date        : %s\n", item->date);
    printf("Reported by : %s\n", item->reporter);

    if (item->contactType == 'P') {
        printf("Phone       : %s\n", item->contact.phone);
    } else {
        printf("Email       : %s\n", item->contact.email);
    }

    printf("Status      : %s\n", item->status ? "Resolved" : "Open");
}

/* Add a lost or found item */
void addItem(char type)
{
    struct Item item;

    if (!ensureCapacity()) {
        return;
    }

    memset(&item, 0, sizeof(item));
    item.id = generateId();
    item.type = type;
    item.status = 0;

    printf("\n--- Report %s Item ---\n", type == 'L' ? "Lost" : "Found");
    readLine("Item name: ", item.name, (int)sizeof(item.name));
    readLine("Description: ", item.description,
             (int)sizeof(item.description));
    readLine("Location: ", item.location, (int)sizeof(item.location));
    readDate(item.date);
    readLine("Reported by: ", item.reporter,
             (int)sizeof(item.reporter));
    readContact(&item);

    items[count++] = item;
    saveData();

    printf("Record added successfully. Item ID: %d\n", item.id);
}

/* Display every saved record */
void displayAll(void)
{
    int i;

    if (count == 0) {
        printf("\nNo records available.\n");
        return;
    }

    printHeader();
    for (i = 0; i < count; i++) {
        printRow(&items[i]);
    }
}

/* Search by item name, description or location */
void searchItems(void)
{
    char keyword[80];
    int i, matches = 0;

    if (count == 0) {
        printf("\nNo records available.\n");
        return;
    }

    readLine("Enter search keyword: ", keyword, (int)sizeof(keyword));

    for (i = 0; i < count; i++) {
        if (containsIgnoreCase(items[i].name, keyword) ||
            containsIgnoreCase(items[i].description, keyword) ||
            containsIgnoreCase(items[i].location, keyword)) {
            if (matches == 0) {
                printHeader();
            }
            printRow(&items[i]);
            matches++;
        }
    }

    if (matches == 0) {
        printf("No matching records found.\n");
    } else {
        printf("%d matching record(s) found.\n", matches);
    }
}

/* View complete details using an ID */
void viewDetails(void)
{
    int id;
    struct Item *item;

    id = readInt("Enter item ID: ", 1, 999999);
    item = findById(id);

    if (item == NULL) {
        printf("Record not found.\n");
    } else {
        printDetails(item);
    }
}

/* Update selected fields of a record */
void updateItem(void)
{
    int id, choice;
    struct Item *item;

    id = readInt("Enter item ID to update: ", 1, 999999);
    item = findById(id);

    if (item == NULL) {
        printf("Record not found.\n");
        return;
    }

    printf("\n1. Item name\n2. Description\n3. Location\n");
    printf("4. Date\n5. Reporter name\n6. Contact details\n");
    choice = readInt("Choose field: ", 1, 6);

    switch (choice) {
        case 1:
            readLine("New item name: ", item->name,
                     (int)sizeof(item->name));
            break;
        case 2:
            readLine("New description: ", item->description,
                     (int)sizeof(item->description));
            break;
        case 3:
            readLine("New location: ", item->location,
                     (int)sizeof(item->location));
            break;
        case 4:
            readDate(item->date);
            break;
        case 5:
            readLine("New reporter name: ", item->reporter,
                     (int)sizeof(item->reporter));
            break;
        case 6:
            readContact(item);
            break;
    }

    saveData();
    printf("Record updated successfully.\n");
}

/* Delete a record after confirmation */
void deleteItem(void)
{
    int id, i;
    char answer[8];
    struct Item *item;

    id = readInt("Enter item ID to delete: ", 1, 999999);
    item = findById(id);

    if (item == NULL) {
        printf("Record not found.\n");
        return;
    }

    readLine("Delete this record? (Y/N): ", answer, (int)sizeof(answer));
    if (toupper((unsigned char)answer[0]) != 'Y') {
        printf("Deletion cancelled.\n");
        return;
    }

    i = (int)(item - items);
    for (; i < count - 1; i++) {
        items[i] = items[i + 1];
    }
    count--;

    saveData();
    printf("Record deleted successfully.\n");
}

/* Mark a record as resolved */
void resolveItem(void)
{
    int id;
    struct Item *item;

    id = readInt("Enter item ID to resolve: ", 1, 999999);
    item = findById(id);

    if (item == NULL) {
        printf("Record not found.\n");
    } else if (item->status == 1) {
        printf("This record is already resolved.\n");
    } else {
        item->status = 1;
        saveData();
        printf("Record marked as resolved.\n");
    }
}

/* Display possible matches between open lost and found records */
void matchItems(void)
{
    int i, j, matches = 0;

    printf("\n--- Possible Lost and Found Matches ---\n");

    for (i = 0; i < count; i++) {
        if (items[i].type != 'L' || items[i].status != 0) {
            continue;
        }

        for (j = 0; j < count; j++) {
            if (items[j].type != 'F' || items[j].status != 0) {
                continue;
            }

            if (containsIgnoreCase(items[i].name, items[j].name) ||
                containsIgnoreCase(items[j].name, items[i].name)) {
                printf("Possible match: Lost ID %d (%s) <--> "
                       "Found ID %d (%s)\n",
                       items[i].id, items[i].name,
                       items[j].id, items[j].name);
                matches++;
            }
        }
    }

    if (matches == 0) {
        printf("No possible matches found.\n");
    } else {
        printf("Total possible matches: %d\n", matches);
    }
}

/* Recursively count open records */
int countOpen(int index)
{
    if (index >= count) {
        return 0;
    }

    return (items[index].status == 0 ? 1 : 0) +
           countOpen(index + 1);
}

/* Display system statistics */
void statistics(void)
{
    int i;
    int lost = 0, found = 0, resolved = 0;
    int open;

    for (i = 0; i < count; i++) {
        if (items[i].type == 'L') {
            lost++;
        } else if (items[i].type == 'F') {
            found++;
        }

        if (items[i].status == 1) {
            resolved++;
        }
    }

    open = countOpen(0);

    printf("\n--- System Statistics ---\n");
    printf("Total records    : %d\n", count);
    printf("Lost records     : %d\n", lost);
    printf("Found records    : %d\n", found);
    printf("Resolved records : %d\n", resolved);
    printf("Open records     : %d\n", open);
}

/* Main menu */
void menu(void)
{
    int choice;

    do {
        printf("\n========== LOST AND FOUND MANAGEMENT SYSTEM ==========\n");
        printf("1. Report Lost Item\n");
        printf("2. Report Found Item\n");
        printf("3. Display All Records\n");
        printf("4. Search Records\n");
        printf("5. View Record Details\n");
        printf("6. Update Record\n");
        printf("7. Delete Record\n");
        printf("8. Resolve Record\n");
        printf("9. Find Possible Matches\n");
        printf("10. View Statistics\n");
        printf("0. Exit\n");

        choice = readInt("Enter your choice: ", 0, 10);

        switch (choice) {
            case 1:
                addItem('L');
                break;
            case 2:
                addItem('F');
                break;
            case 3:
                displayAll();
                break;
            case 4:
                searchItems();
                break;
            case 5:
                viewDetails();
                break;
            case 6:
                updateItem();
                break;
            case 7:
                deleteItem();
                break;
            case 8:
                resolveItem();
                break;
            case 9:
                matchItems();
                break;
            case 10:
                statistics();
                break;
            case 0:
                saveData();
                printf("Data saved. Thank you!\n");
                break;
        }
    } while (choice != 0);
}

/* Program entry point */
int main(void)
{
    loadData();
    menu();

    free(items);
    items = NULL;

    return 0;
}
