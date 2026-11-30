#ifndef RENTAL_HELPER
#define RENTAL_HELPER

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <time.h>

#include "../env.h"
#include "../struct.c"
#include "./utilities.c"
#include "./vehicleHelper.c"

// Create rental record
int addRentalDb(Rental rental)
{
    if (rental.vehicleCount <= 0 ||
        rental.vehicleCount > MAX_RENTAL_VEHICLES)
    {
        return 0;
    }

    // Check whether user exists
    if (!recordExists(rental.userId, USER_DATA))
    {
        printf("User does not exist.\n");
        return 0;
    }

    rental.grandTotal = 0;

    // Validate vehicles and calculate individual amounts
    for (int i = 0; i < rental.vehicleCount; i++)
    {
        if (rental.vehicleIds[i] <= 0 ||
            rental.totalDays[i] <= 0)
        {
            return 0;
        }

        // Prevent duplicate vehicle IDs
        for (int j = 0; j < i; j++)
        {
            if (rental.vehicleIds[i] == rental.vehicleIds[j])
            {
                printf("Duplicate vehicle found.\n");
                return 0;
            }
        }

        Vehicle vehicle;

        // Fetch vehicle details
        if (!getVehicleDetails(rental.vehicleIds[i], &vehicle))
        {
            printf("Vehicle %d does not exist.\n", rental.vehicleIds[i]);
            return 0;
        }

        // Check vehicle availability again
        if (!vehicle.isAvailable)
        {
            printf("Vehicle %d is no longer available.\n",
                   rental.vehicleIds[i]);
            return 0;
        }

        // Calculate individual rental amount
        rental.totalAmounts[i] =
            vehicle.dailyRate * rental.totalDays[i];

        rental.lateFees[i] = 0;
        rental.returned[i] = false;

        rental.grandTotal += rental.totalAmounts[i];
    }

    // Get current date
    time_t currentTime = time(NULL);
    struct tm *currentDate = localtime(&currentTime);

    if (currentDate == NULL)
    {
        return -1;
    }

    struct tm startingDate = *currentDate;

    strftime(rental.startingDate,
             sizeof(rental.startingDate),
             "%Y-%m-%d",
             &startingDate);

    // Calculate return dates
    for (int i = 0; i < rental.vehicleCount; i++)
    {
        struct tm returnDate = startingDate;

        returnDate.tm_mday += rental.totalDays[i];

        mktime(&returnDate);

        strftime(rental.returnDates[i],
                 sizeof(rental.returnDates[i]),
                 "%Y-%m-%d",
                 &returnDate);
    }

    strcpy(rental.status, "Active");

    // Create rental file and header if it does not exist or is empty
    FILE *file = fopen(RENTAL_DATA, "a+");

    if (file == NULL)
    {
        printf("Error opening rental database.\n");
        return -1;
    }

    fseek(file, 0, SEEK_END);

    if (ftell(file) == 0)
    {
        fprintf(file,
                "rentalId,userId,startingDate,vehicleCount,"
                "vehicleIds,totalDays,returnDates,totalAmounts,"
                "lateFees,returned,grandTotal,status\n");
    }

    fclose(file);

    // Generate rental ID
    rental.rentalId = nextId(RENTAL_DATA);

    // Open file to insert rental
    file = fopen(RENTAL_DATA, "a");

    if (file == NULL)
    {
        printf("Error opening rental database.\n");
        return -1;
    }

    // Insert basic rental information
    fprintf(file, "%d,%d,%s,%d,",
            rental.rentalId,
            rental.userId,
            rental.startingDate,
            rental.vehicleCount);

    // Insert vehicle IDs
    for (int i = 0; i < rental.vehicleCount; i++)
    {
        fprintf(file, "%s%d",
                i == 0 ? "" : ";",
                rental.vehicleIds[i]);
    }

    fprintf(file, ",");

    // Insert rental days
    for (int i = 0; i < rental.vehicleCount; i++)
    {
        fprintf(file, "%s%d",
                i == 0 ? "" : ";",
                rental.totalDays[i]);
    }

    fprintf(file, ",");

    // Insert return dates
    for (int i = 0; i < rental.vehicleCount; i++)
    {
        fprintf(file, "%s%s",
                i == 0 ? "" : ";",
                rental.returnDates[i]);
    }

    fprintf(file, ",");

    // Insert individual amounts
    for (int i = 0; i < rental.vehicleCount; i++)
    {
        fprintf(file, "%s%.2f",
                i == 0 ? "" : ";",
                rental.totalAmounts[i]);
    }

    fprintf(file, ",");

    // Insert individual late fees
    for (int i = 0; i < rental.vehicleCount; i++)
    {
        fprintf(file, "%s%.2f",
                i == 0 ? "" : ";",
                rental.lateFees[i]);
    }

    fprintf(file, ",");

    // Insert returned flag for each vehicle: 1 returned, 0 still out
    for (int i = 0; i < rental.vehicleCount; i++)
    {
        fprintf(file, "%s%d",
                i == 0 ? "" : ";",
                rental.returned[i] ? 1 : 0);
    }

    // Insert grand total and rental status
    fprintf(file, ",%.2f,%s\n",
            rental.grandTotal,
            rental.status);

    fclose(file);

    // Mark all rented vehicles as unavailable
    for (int i = 0; i < rental.vehicleCount; i++)
    {
        updateVehicleAvailability(rental.vehicleIds[i], false);
    }

    // Display saved rental details
    printf("\n========== RENTAL DETAILS ==========\n");
    printf("Rental ID: %d\n", rental.rentalId);
    printf("Starting Date: %s\n", rental.startingDate);

    for (int i = 0; i < rental.vehicleCount; i++)
    {
        printf("\nVehicle ID: %d\n", rental.vehicleIds[i]);
        printf("Rental Days: %d\n", rental.totalDays[i]);
        printf("Return Date: %s\n", rental.returnDates[i]);
        printf("Amount: %.2f\n", rental.totalAmounts[i]);
        printf("Returned: %s\n", rental.returned[i] ? "Yes" : "No");
    }

    printf("\nGrand Total: %.2f\n", rental.grandTotal);
    printf("Status: %s\n", rental.status);
    printf("====================================\n");

    return 1;
}

// Rental filters
int filterRentalDb(const char filterField[], const char filterValue[], Rental results[], int maxResults)
{
    FILE *file = openFile(RENTAL_DATA);

    if (file == NULL)
    {
        return -1;
    }

    char line[2048];
    Rental rental;
    int count = 0;

    char rentalId[20], userId[20], startingDate[20], vehicleCount[20];
    char vehicleIds[200], totalDays[200], returnDates[300];
    char totalAmounts[200], lateFees[200], returned[200];
    char grandTotal[30], status[30];

    while (fgets(line, sizeof(line), file) != NULL)
    {
        if (sscanf(line,
                   "%19[^,],%19[^,],%19[^,],%19[^,],%199[^,],%199[^,],%299[^,],%199[^,],%199[^,],%199[^,],%29[^,],%29[^\r\n]",
                   rentalId, userId, startingDate, vehicleCount,
                   vehicleIds, totalDays, returnDates, totalAmounts,
                   lateFees, returned, grandTotal, status) != 12)
            continue;

        bool match = false;

        if (strcmp(filterField, "rentalId") == 0)
            match = atoi(rentalId) == atoi(filterValue);
        else if (strcmp(filterField, "userId") == 0)
            match = atoi(userId) == atoi(filterValue);
        else if (strcmp(filterField, "status") == 0)
            match = strcmp(status, filterValue) == 0;
        else if (strcmp(filterField, "startingDate") == 0)
            match = strcmp(startingDate, filterValue) == 0;

        if (match && count < maxResults)
        {
            rental.rentalId = atoi(rentalId);
            rental.userId = atoi(userId);
            strcpy(rental.startingDate, startingDate);
            rental.vehicleCount = atoi(vehicleCount);

            // Extract vehicle IDs
            char *token = strtok(vehicleIds, ";");

            for (int i = 0; token != NULL && i < rental.vehicleCount; i++)
            {
                rental.vehicleIds[i] = atoi(token);
                token = strtok(NULL, ";");
            }

            // Extract total days
            token = strtok(totalDays, ";");

            for (int i = 0; token != NULL && i < rental.vehicleCount; i++)
            {
                rental.totalDays[i] = atoi(token);
                token = strtok(NULL, ";");
            }

            // Extract return dates
            token = strtok(returnDates, ";");

            for (int i = 0; token != NULL && i < rental.vehicleCount; i++)
            {
                strcpy(rental.returnDates[i], token);
                token = strtok(NULL, ";");
            }

            // Extract total amounts
            token = strtok(totalAmounts, ";");

            for (int i = 0; token != NULL && i < rental.vehicleCount; i++)
            {
                rental.totalAmounts[i] = atof(token);
                token = strtok(NULL, ";");
            }

            // Extract late fees
            token = strtok(lateFees, ";");

            for (int i = 0; token != NULL && i < rental.vehicleCount; i++)
            {
                rental.lateFees[i] = atof(token);
                token = strtok(NULL, ";");
            }

            // Extract returned status
            token = strtok(returned, ";");

            for (int i = 0; token != NULL && i < rental.vehicleCount; i++)
            {
                rental.returned[i] = atoi(token);
                token = strtok(NULL, ";");
            }

            rental.grandTotal = atof(grandTotal);
            strcpy(rental.status, status);

            results[count] = rental;
            count++;
        }
    }

    fclose(file);
    return count;
}

// Extract only active rentals from the list
int extractActiveRental(Rental rentals[], int count)
{
    int activeCount = 0;

    for (int i = 0; i < count; i++)
    {
        if (strcmp(rentals[i].status, "Active") == 0)
        {
            rentals[activeCount] = rentals[i];
            activeCount++;
        }
    }

    return activeCount;
}

// View details of a rental
void viewRental(Rental rental)
{
    FILE *file = openFile(USER_DATA);

    char line[512];
    char username[50] = "Unknown";

    // Get the customer's username
    if (file != NULL)
    {
        int userId;
        char storedUsername[50];

        while (fgets(line, sizeof(line), file) != NULL)
        {
            if (sscanf(line, "%d,%49[^,]", &userId, storedUsername) == 2)
            {
                if (userId == rental.userId)
                {
                    strcpy(username, storedUsername);
                    break;
                }
            }
        }

        fclose(file);
    }

    printf("\nRental ID: %d\n", rental.rentalId);
    printf("Customer: %s\n", username);
    printf("Starting Date: %s\n", rental.startingDate);
    printf("Status: %s\n", rental.status);

    // Display each vehicle in the rental
    for (int i = 0; i < rental.vehicleCount; i++)
    {
        Vehicle vehicle;

        printf("\nVehicle %d\n", i + 1);

        if (getVehicleDetails(rental.vehicleIds[i], &vehicle))
        {
            printf("Brand: %s\n", vehicle.brand);
            printf("Model: %s\n", vehicle.model);
        }
        else
        {
            printf("Vehicle details could not be found.\n");
        }

        printf("Total Days: %d\n", rental.totalDays[i]);
        printf("Return Date: %s\n", rental.returnDates[i]);
    }

    printf("----------------------------------------\n");
}

// Retrieve all rentals from the database
int viewAllRentalsDb(Rental results[], int maxResults)
{
    FILE *file = openFile(RENTAL_DATA);

    if (file == NULL)
        return -1;

    char line[2048];
    int count = 0;

    while (fgets(line, sizeof(line), file) && count < maxResults)
    {
        Rental rental;

        char rentalId[20], userId[20], startingDate[20];
        char vehicleCount[20], vehicleIds[200], totalDays[200];
        char returnDates[300], totalAmounts[200], lateFees[200];
        char returned[200], grandTotal[30], status[30];

        if (sscanf(line,
            "%19[^,],%19[^,],%19[^,],%19[^,],%199[^,],%199[^,],%299[^,],%199[^,],%199[^,],%199[^,],%29[^,],%29[^\r\n]",
            rentalId, userId, startingDate, vehicleCount, vehicleIds,
            totalDays, returnDates, totalAmounts, lateFees, returned,
            grandTotal, status) != 12)
        {
            continue;
        }

        rental.rentalId = atoi(rentalId);
        rental.userId = atoi(userId);
        strcpy(rental.startingDate, startingDate);
        rental.vehicleCount = atoi(vehicleCount);
        rental.grandTotal = atof(grandTotal);
        strcpy(rental.status, status);

        char *token;

        token = strtok(vehicleIds, ";");
        for (int i = 0; token != NULL && i < rental.vehicleCount; i++)
        {
            rental.vehicleIds[i] = atoi(token);
            token = strtok(NULL, ";");
        }

        token = strtok(totalDays, ";");
        for (int i = 0; token != NULL && i < rental.vehicleCount; i++)
        {
            rental.totalDays[i] = atoi(token);
            token = strtok(NULL, ";");
        }

        token = strtok(returnDates, ";");
        for (int i = 0; token != NULL && i < rental.vehicleCount; i++)
        {
            strcpy(rental.returnDates[i], token);
            token = strtok(NULL, ";");
        }

        token = strtok(totalAmounts, ";");
        for (int i = 0; token != NULL && i < rental.vehicleCount; i++)
        {
            rental.totalAmounts[i] = atof(token);
            token = strtok(NULL, ";");
        }

        token = strtok(lateFees, ";");
        for (int i = 0; token != NULL && i < rental.vehicleCount; i++)
        {
            rental.lateFees[i] = atof(token);
            token = strtok(NULL, ";");
        }

        token = strtok(returned, ";");
        for (int i = 0; token != NULL && i < rental.vehicleCount; i++)
        {
            rental.returned[i] = atoi(token);
            token = strtok(NULL, ";");
        }

        results[count] = rental;
        count++;
    }

    fclose(file);
    return count;
}

#endif