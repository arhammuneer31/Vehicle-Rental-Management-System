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
        printf("Vehicle ID: %d\n", rental.vehicleIds[i]);
        printf("Returned: %s\n", rental.returned[i] ? "Yes" : "No");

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

// Formats the rental record by adding colons (:) between multivalue fields
void formatRentalRecord(FILE *file, Rental rental)
{
    fprintf(file, "%d,%d,%s,%d,",
            rental.rentalId,
            rental.userId,
            rental.startingDate,
            rental.vehicleCount);

    for (int i = 0; i < rental.vehicleCount; i++)
    {
        fprintf(file, "%s%d",
                i == 0 ? "" : ";",
                rental.vehicleIds[i]);
    }

    fprintf(file, ",");

    for (int i = 0; i < rental.vehicleCount; i++)
    {
        fprintf(file, "%s%d",
                i == 0 ? "" : ";",
                rental.totalDays[i]);
    }

    fprintf(file, ",");

    for (int i = 0; i < rental.vehicleCount; i++)
    {
        fprintf(file, "%s%s",
                i == 0 ? "" : ";",
                rental.returnDates[i]);
    }

    fprintf(file, ",");

    for (int i = 0; i < rental.vehicleCount; i++)
    {
        fprintf(file, "%s%.2f",
                i == 0 ? "" : ";",
                rental.totalAmounts[i]);
    }

    fprintf(file, ",");

    for (int i = 0; i < rental.vehicleCount; i++)
    {
        fprintf(file, "%s%.2f",
                i == 0 ? "" : ";",
                rental.lateFees[i]);
    }

    fprintf(file, ",");

    for (int i = 0; i < rental.vehicleCount; i++)
    {
        fprintf(file, "%s%d",
                i == 0 ? "" : ";",
                rental.returned[i] ? 1 : 0);
    }

    fprintf(file, ",%.2f,%s\n",
            rental.grandTotal,
            rental.status);
}

// Update a rental record in the database
int updateRentalDb(Rental rental)
{
    FILE *file = openFile(RENTAL_DATA);

    if (file == NULL)
    {
        return -1;
    }

    FILE *temp = fopen(TEMP_DATA, "w");

    if (temp == NULL)
    {
        printf("Error creating temporary file.\n");
        fclose(file);
        return -1;
    }

    fprintf(temp, "rentalId,userId,startingDate,vehicleCount,vehicleIds,totalDays,returnDates,totalAmounts,lateFees,returned,grandTotal,status\n");

    char line[2048];
    int currentId;
    int found = 0;

    while (fgets(line, sizeof(line), file) != NULL)
    {
        if (sscanf(line, "%d,", &currentId) == 1 && currentId == rental.rentalId)
        {
            found = 1;
            formatRentalRecord(temp, rental);
        }
        else
        {
            fputs(line, temp);
        }
    }

    fclose(file);
    fclose(temp);

    if (!found)
    {
        remove(TEMP_DATA);
        return 0;
    }

    if (remove(RENTAL_DATA) != 0)
    {
        remove(TEMP_DATA);
        return -1;
    }

    if (rename(TEMP_DATA, RENTAL_DATA) != 0)
        return -1;

    return 1;
}

// Return an individual vehicle from a rental
int returnRentalVehicleDb(int rentalId, int vehicleId)
{
    Rental results[MAX_RENTALS];

    char rentalIdString[20];
    sprintf(rentalIdString, "%d", rentalId);

    int count = filterRentalDb("rentalId", rentalIdString, results, MAX_RENTALS);

    if (count <= 0)
    {
        return count == -1 ? -1 : 0;
    }

    Rental rental = results[0];

    // Find the vehicle inside this rental
    int vehicleIndex = -1;

    for (int i = 0; i < rental.vehicleCount; i++)
    {
        if (rental.vehicleIds[i] == vehicleId)
        {
            vehicleIndex = i;
            break;
        }
    }

    if (vehicleIndex == -1)
    {
        printf("Entered vehicle ID does not belong in the rental.\n");
        return 0;
    }

    // Check whether the vehicle has already been returned
    if (rental.returned[vehicleIndex])
    {
        printf("This vehicle has already been returned.\n");
        return 0;
    }

    // Fetch vehicle details
    Vehicle vehicle;

    if (!getVehicleDetails(vehicleId, &vehicle))
    {
        printf("Unable to retrieve vehicle details.\n");
        return 0;
    }

    // Get today's date
    time_t currentTime = time(NULL);
    struct tm *currentDate = localtime(&currentTime);

    if (currentDate == NULL)
        return -1;

    char actualReturnDate[20];

    strftime(actualReturnDate, sizeof(actualReturnDate),
             "%Y-%m-%d", currentDate);

    // Calculate difference between expected and actual return dates
    int difference = dateDifference(
        rental.returnDates[vehicleIndex],
        actualReturnDate
    );

    if (difference > 0)
    {
        // Vehicle returned early
        float refund = vehicle.dailyRate * difference;

        rental.totalAmounts[vehicleIndex] -= refund;

        printf("\nVehicle returned %d day(s) early.\n", difference);
        printf("Amount reduced: %.2f\n", refund);
    }
    else if (difference < 0)
    {
        // Vehicle returned late
        int lateDays = abs(difference);

        rental.lateFees[vehicleIndex] =
            vehicle.dailyLateFee * lateDays;

        printf("\nVehicle returned %d day(s) late.\n", lateDays);
        printf("Late fee: %.2f\n", rental.lateFees[vehicleIndex]);
    }
    else
    {
        printf("\nVehicle returned on time.\n");
    }

    // Update actual return date
    strcpy(rental.returnDates[vehicleIndex], actualReturnDate);

    // Mark vehicle as returned
    rental.returned[vehicleIndex] = true;

    // Recalculate grand total
    rental.grandTotal = 0;

    for (int i = 0; i < rental.vehicleCount; i++)
    {
        rental.grandTotal += rental.totalAmounts[i];
        rental.grandTotal += rental.lateFees[i];
    }

    // Check whether all vehicles have been returned
    bool allReturned = true;

    for (int i = 0; i < rental.vehicleCount; i++)
    {
        if (!rental.returned[i])
        {
            allReturned = false;
            break;
        }
    }

    if (allReturned)
    {
        strcpy(rental.status, "Completed");
    }

    // Update rental in database
    int result = updateRentalDb(rental);

    if (result != 1)
    {
        return result == -1 ? -1 : 0;
    }

    // Make the returned vehicle available again
    updateVehicleAvailability(vehicleId, true);

    printf("\nVehicle returned successfully!\n");
    printf("Updated Rental Total: %.2f\n", rental.grandTotal);

    if (allReturned)
    {
        printf("\nAll vehicles have been returned.\n");
        printf("Rental ID %d is now Completed.\n", rental.rentalId);

        return 2;
    }

    return 1;
}

// Cancel a rental
int cancelRentalDb(Rental rental)
{
    // Get today's date
    time_t currentTime = time(NULL);
    struct tm *currentDate = localtime(&currentTime);

    if (currentDate == NULL)
    {
        return -1;
    }

    char actualReturnDate[20];

    strftime(actualReturnDate, sizeof(actualReturnDate), "%Y-%m-%d", currentDate);

    // Process all vehicles in the rental
    for (int i = 0; i < rental.vehicleCount; i++)
    {
        // Skip vehicles that have already been returned
        if (rental.returned[i])
        {
            continue;
        }

        // Fetch vehicle details
        Vehicle vehicle;

        if (!getVehicleDetails(rental.vehicleIds[i], &vehicle))
        {
            return 0;
        }

        // Calculate difference between expected and actual return dates
        int difference = dateDifference(rental.returnDates[i], actualReturnDate);

        if (difference > 0)
        {
            // Vehicle returned early
            float refund = vehicle.dailyRate * difference;

            rental.totalAmounts[i] -= refund;

            printf("\nVehicle ID %d returned %d day(s) early.\n",rental.vehicleIds[i], difference);

            printf("Amount reduced: %.2f\n", refund);
        }
        else if (difference < 0)
        {
            // Vehicle returned late
            int lateDays = abs(difference);

            rental.lateFees[i] = vehicle.dailyLateFee * lateDays;

            printf("\nVehicle ID %d returned %d day(s) late.\n", rental.vehicleIds[i], lateDays);

            printf("Late fee: %.2f\n", rental.lateFees[i]);
        }
        else
        {
            printf("\nVehicle ID %d returned on time.\n", rental.vehicleIds[i]);
        }

        // Update actual return date
        strcpy(rental.returnDates[i], actualReturnDate);

        // Mark vehicle as returned
        rental.returned[i] = true;
    }

    // Recalculate grand total
    rental.grandTotal = 0;

    for (int i = 0; i < rental.vehicleCount; i++)
    {
        rental.grandTotal += rental.totalAmounts[i];
        rental.grandTotal += rental.lateFees[i];
    }

    // Update rental status
    strcpy(rental.status, "Cancelled");

    // Update rental in database
    int result = updateRentalDb(rental);

    if (result != 1)
    {
        return result == -1 ? -1 : 0;
    }

    // Make all vehicles in the rental available again
    for (int i = 0; i < rental.vehicleCount; i++)
    {
        updateVehicleAvailability(rental.vehicleIds[i], true);
    }

    printf("\nRental ID: %d\n", rental.rentalId);
    printf("Cancellation Total: %.2f\n", rental.grandTotal);

    if (rental.grandTotal == 0)
    {
        printf("No payment is required for this cancellation.\n");
    }

    return 1;
}

// Display rental invoice
void viewInvoiceDb(Rental rental)
{
    // Fetch customer details
    FILE *userFile = openFile(USER_DATA);

    if (userFile == NULL)
    {
        printf("Unable to retrieve customer details.\n");
        return;
    }

    char line[512];
    int userId, isAdmin;
    char username[50], email[100], password[50];

    char customerName[50] = "Unknown";

    while (fgets(line, sizeof(line), userFile) != NULL)
    {
        if (sscanf(line, "%d,%49[^,],%99[^,],%49[^,],%d",
                   &userId, username, email, password, &isAdmin) == 5)
        {
            if (userId == rental.userId)
            {
                strcpy(customerName, username);
                break;
            }
        }
    }

    fclose(userFile);

    printf("\n");
    printf("============================================\n");
    printf("                 V RENTAL                   \n");
    printf("             INVOICE / RECEIPT               \n");
    printf("============================================\n");

    printf("Customer Name : %s\n", customerName);
    printf("Rental ID     : %d\n", rental.rentalId);
    printf("Starting Date : %s\n", rental.startingDate);
    printf("Rental Status : %s\n", rental.status);

    printf("--------------------------------------------\n");
    printf("                 VEHICLES                   \n");
    printf("--------------------------------------------\n");

    float totalDeductions = 0;
    float totalLateFees = 0;

    for (int i = 0; i < rental.vehicleCount; i++)
    {
        Vehicle vehicle;

        if (!getVehicleDetails(rental.vehicleIds[i], &vehicle))
        {
            printf("Unable to retrieve vehicle ID %d.\n",
                   rental.vehicleIds[i]);
            continue;
        }

        float originalAmount =
            vehicle.dailyRate * rental.totalDays[i];

        float deduction =
            originalAmount - rental.totalAmounts[i];

        if (deduction < 0)
            deduction = 0;

        totalDeductions += deduction;
        totalLateFees += rental.lateFees[i];

        printf("\nVehicle ID    : %d\n", rental.vehicleIds[i]);
        printf("Vehicle       : %s %s\n",
               vehicle.brand, vehicle.model);

        printf("Daily Rate    : Rs. %.2f\n", vehicle.dailyRate);
        printf("Daily Late Fee: Rs. %.2f\n", vehicle.dailyLateFee);

        printf("Rental Days   : %d\n", rental.totalDays[i]);

        printf("Rental Cost   : Rs. %.2f\n", originalAmount);

        printf("Early Return Adjustment: Rs. %.2f\n", deduction);

        printf("Additional Late Fee: Rs. %.2f\n",
               rental.lateFees[i]);

        printf("Return Date   : %s\n",
               rental.returnDates[i]);

        printf("--------------------------------------------\n");
    }

    printf("\n");
    printf("Total Early Return Adjustments: Rs. %.2f\n", totalDeductions);
    printf("Total Late Fees  : Rs. %.2f\n", totalLateFees);

    printf("--------------------------------------------\n");
    printf("GRAND TOTAL      : Rs. %.2f\n", rental.grandTotal);
    printf("============================================\n");

    printf("\n       THANK YOU FOR CHOOSING V RENTAL!\n");
    printf("============================================\n");
}

// Process simulated payment
void processPayment(float amount)
{
    char input[50];
    char cardNumber[30];
    char expiryMonth[5];
    char expiryYear[5];
    char cvc[5];

    int choice;

    printf("\n========== PAYMENT ==========\n");
    printf("Amount to Pay: Rs. %.2f\n", amount);

    printf("\n1. Card Payment\n");
    printf("2. Cash Payment\n");

    readLine("Select Payment Method: ", input, sizeof(input));

    choice = atoi(input);

    if (choice == 2)
    {
        printf("\nPlease pay Rs. %.2f at checkout.\n", amount);
        printf("Thank you for choosing V Rental!\n");
        return;
    }

    else if (choice == 1)
    {
        printf("\n========== CARD DETAILS ==========\n");

        readLine("Enter Card Number: ",
                 cardNumber, sizeof(cardNumber));

        readLine("Enter Expiry Month: ",
                 expiryMonth, sizeof(expiryMonth));

        readLine("Enter Expiry Year: ",
                 expiryYear, sizeof(expiryYear));

        readLine("Enter CVC: ",
                 cvc, sizeof(cvc));

        // Simulate payment processing
        srand((unsigned int)time(NULL));

        int delay = (rand() % 5) + 3;

        printf("\nPayment processing...\n");

        Sleep(delay * 1000);

        printf("\nPayment processed successfully!\n");
        printf("Amount Paid: Rs. %.2f\n", amount);
        printf("Thank you for choosing V Rental!\n");
    }

    else
    {
        printf("Invalid payment method.\n");
    }
}

#endif