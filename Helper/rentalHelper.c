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

#endif