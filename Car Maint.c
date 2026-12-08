#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_RECORDS 100
#define FILENAME "maintenance_log.txt"

// maintenance entry
struct MaintenanceRecord
{
    char itemName[50];
    char date[20];
    int mileage;
    int interval;
};

// clear input buffer
void clearBuffer()
{
    int c;
    while ((c = getchar()) != '\n' && c != EOF)
    {
    }
}

// remove newline
void removeNewline(char text[])
{
    int i = 0;
    while (text[i] != '\0')
    {
        if (text[i] == '\n' || text[i] == '\r')
        {
            text[i] = '\0';
            break;
        }
        i++;
    }
}

// save to file
void saveRecords(struct MaintenanceRecord records[], int count)
{
    FILE* file = NULL;
    if (fopen_s(&file, FILENAME, "w") != 0 || file == NULL)
    {
        printf("Error saving file.\n");
        return;
    }

    for (int i = 0; i < count; i++)
    {
        fprintf(file, "%s\n%s\n%d\n%d\n",
            records[i].itemName,
            records[i].date,
            records[i].mileage,
            records[i].interval);
    }

    fclose(file);
}

// load from file
int loadRecords(struct MaintenanceRecord records[])
{
    FILE* file = NULL;
    if (fopen_s(&file, FILENAME, "r") != 0 || file == NULL)
    {
        return 0;
    }

    int count = 0;
    char numBuf[32];

    while (count < MAX_RECORDS && fgets(records[count].itemName, 50, file) != NULL)
    {
        removeNewline(records[count].itemName);

        if (fgets(records[count].date, 20, file) == NULL) break;
        removeNewline(records[count].date);

        if (fgets(numBuf, 32, file) == NULL) break;
        records[count].mileage = atoi(numBuf);

        if (fgets(numBuf, 32, file) == NULL) break;
        records[count].interval = atoi(numBuf);

        count++;
    }

    fclose(file);
    return count;
}

// log new service
int addRecord(struct MaintenanceRecord records[], int count, const char presetName[], int defaultInterval)
{
    if (count >= MAX_RECORDS)
    {
        printf("\nMaintenance log is full!\n");
        return count;
    }

    if (presetName[0] != '\0')
    {
        strcpy_s(records[count].itemName, 50, presetName);
        printf("\n--- Log %s ---\n", presetName);
    }
    else
    {
        printf("\n--- Add Custom Maintenance Item ---\n");
        printf("Enter item name (ex: Brake Pads, Rotors, Spark Plugs): ");
        fgets(records[count].itemName, 50, stdin);
        removeNewline(records[count].itemName);
    }

    printf("Enter date (MM/DD/YYYY): ");
    fgets(records[count].date, 20, stdin);
    removeNewline(records[count].date);

    printf("Enter mileage when service was done: ");
    while (scanf_s("%d", &records[count].mileage) != 1 || records[count].mileage < 0)
    {
        clearBuffer();
        printf("Invalid input. Enter a whole number (0 or higher): ");
    }
    clearBuffer();

    if (defaultInterval > 0)
    {
        records[count].interval = defaultInterval;
        printf("Default interval set to every %d miles.\n", defaultInterval);
    }
    else
    {
        printf("Enter recommended service interval in miles (ex: 15000): ");
        while (scanf_s("%d", &records[count].interval) != 1 || records[count].interval <= 0)
        {
            clearBuffer();
            printf("Invalid input. Enter a whole number greater than 0: ");
        }
        clearBuffer();
    }

    count++;
    saveRecords(records, count);
    printf("Maintenance record saved to %s!\n", FILENAME);
    return count;
}

// show log
void viewLog(struct MaintenanceRecord records[], int count)
{
    printf("\n======================= MAINTENANCE LOG =======================\n");
    if (count == 0)
    {
        printf("No maintenance records logged yet.\n");
        return;
    }

    printf("%-4s %-26s %-12s %-10s %-10s\n", "#", "Item", "Date", "Mileage", "Interval");
    printf("---------------------------------------------------------------\n");

    for (int i = 0; i < count; i++)
    {
        printf("%-4d %-26s %-12s %-10d %-10d\n",
            i + 1,
            records[i].itemName,
            records[i].date,
            records[i].mileage,
            records[i].interval);
    }
}

// check overdue
void checkOverdue(struct MaintenanceRecord records[], int count)
{
    if (count == 0)
    {
        printf("\nNo maintenance records to check yet. Log a service first.\n");
        return;
    }

    int currentMileage = 0;
    printf("\nEnter your car's current mileage: ");
    while (scanf_s("%d", &currentMileage) != 1 || currentMileage < 0)
    {
        clearBuffer();
        printf("Invalid input. Enter a whole number (0 or higher): ");
    }
    clearBuffer();

    printf("\n=================== SERVICE STATUS CHECK ===================\n");

    for (int i = 0; i < count; i++)
    {
        // skip older duplicates
        int isLatest = 1;
        for (int j = 0; j < count; j++)
        {
            if (j != i && strcmp(records[i].itemName, records[j].itemName) == 0)
            {
                if (records[j].mileage > records[i].mileage ||
                    (records[j].mileage == records[i].mileage && j > i))
                {
                    isLatest = 0;
                    break;
                }
            }
        }

        if (isLatest == 0)
        {
            continue;
        }

        int nextDue = records[i].mileage + records[i].interval;
        int milesLeft = nextDue - currentMileage;

        if (currentMileage < records[i].mileage)
        {
            printf("%-26s -> Current mileage is below last service (%d mi)\n",
                records[i].itemName, records[i].mileage);
        }
        else if (milesLeft <= 0)
        {
            printf("%-26s -> OVERDUE by %d miles! (Due at %d mi)\n",
                records[i].itemName, -milesLeft, nextDue);
        }
        else
        {
            printf("%-26s -> OK (%d miles left until %d mi)\n",
                records[i].itemName, milesLeft, nextDue);
        }
    }
}

int main()
{
    struct MaintenanceRecord records[MAX_RECORDS];
    int recordCount = loadRecords(records);
    int choice = 0;

    printf("Loaded %d record(s) from %s.\n", recordCount, FILENAME);

    // menu loop
    while (choice != 7)
    {
        printf("\n=== The Number ONE Long Term Car Maintenance Tracker ===\n");
        printf("1. Log Oil Change\n");
        printf("2. Log Transmission Fluid Change\n");
        printf("3. Log Brake Fluid Change\n");
        printf("4. Add Custom Maintenance Item\n");
        printf("5. View Maintenance Log\n");
        printf("6. Check Overdue Maintenance\n");
        printf("7. Save and Exit\n");
        printf("Choose an option (1-7): ");

        if (scanf_s("%d", &choice) != 1)
        {
            choice = 0;
        }
        clearBuffer();

        switch (choice)
        {
        case 1:
            recordCount = addRecord(records, recordCount, "Oil Change", 5000);
            break;
        case 2:
            recordCount = addRecord(records, recordCount, "Transmission Fluid Change", 30000);
            break;
        case 3:
            recordCount = addRecord(records, recordCount, "Brake Fluid Change", 30000);
            break;
        case 4:
            recordCount = addRecord(records, recordCount, "", 0);
            break;
        case 5:
            viewLog(records, recordCount);
            break;
        case 6:
            checkOverdue(records, recordCount);
            break;
        case 7:
            saveRecords(records, recordCount);
            printf("\nRecords saved. Goodbye!\n");
            break;
        default:
            printf("\nInvalid option. Please choose a number from 1 to 7.\n");
            break;
        }
    }

    return 0;
}