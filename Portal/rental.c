#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <time.h>
#include <windows.h>

#include "../env.h"
#include "../struct.c"
#include "../Helper/utilities.c"
#include "../Helper/vehicleHelper.c"
#include "../Helper/rentalHelper.c"

// Add a rental
void addRental()
{
    Rental rental = {0};

    char input[100];
    char choice[10];

    int vehicleId, days;
    int existingIndex;

    rental.userId = getCurrentUserId();

    if (rental.userId == -1)
    {
        printf("Please login first.\n");
        return;
    }

    printf("\n========== CREATE RENTAL ==========\n");

    while (rental.vehicleCount < MAX_RENTAL_VEHICLES)
    {
        printf("\nEnter Vehicle ID (0 to finish): ");
        readLine("", input, sizeof(input));

        vehicleId = atoi(input);

        if (vehicleId == 0)
        {
            break;
        }

        if (vehicleId < 0)
        {
            printf("Invalid vehicle ID.\n");
            continue;
        }

        // Fetch vehicle details
        Vehicle vehicle;

        if (!getVehicleDetails(vehicleId, &vehicle))
        {
            printf("Vehicle does not exist.\n");
            continue;
        }

        // Check vehicle availability
        if (!vehicle.isAvailable)
        {
            printf("This vehicle is not available at the moment.\n");
            continue;
        }

        printf("Enter Number of Rental Days: ");
        readLine("", input, sizeof(input));

        days = atoi(input);

        if (days <= 0)
        {
            printf("Invalid number of days.\n");
            continue;
        }

        // Check whether vehicle already exists in rental
        existingIndex = -1;

        for (int i = 0; i < rental.vehicleCount; i++)
        {
            if (rental.vehicleIds[i] == vehicleId)
            {
                existingIndex = i;
                break;
            }
        }

        if (existingIndex != -1)
        {
            rental.totalDays[existingIndex] += days;

            printf("\nRental days updated for Vehicle ID %d.\n", vehicleId);
        }
        else
        {
            int index = rental.vehicleCount;

            rental.vehicleIds[index] = vehicleId;
            rental.totalDays[index] = days;
            rental.returned[index] = false;

            rental.vehicleCount++;

            printf("\nVehicle added successfully.\n");
        }

        // Display current rental summary
        float grandTotal = 0;

        printf("\n========================== CURRENT RENTAL ==========================\n");
        printf("%-10s %-12s %-15s %-12s %-12s %-12s %-12s %-10s\n",
               "Vehicle ID", "Brand", "Model", "Category", "Days", "Daily Rate", "Total", "Returned");
        printf("-------------------------------------------------------------------------------\n");

        for (int i = 0; i < rental.vehicleCount; i++)
        {
            Vehicle vehicle;

            if (!getVehicleDetails(rental.vehicleIds[i], &vehicle))
            {
                continue;
            }

            float totalAmount = vehicle.dailyRate * rental.totalDays[i];

            printf("%-10d %-12s %-15s %-12s %-12d %-12.2f %-12.2f %-10s\n",
                   vehicle.vehicleId,
                   vehicle.brand,
                   vehicle.model,
                   vehicle.category,
                   rental.totalDays[i],
                   vehicle.dailyRate,
                   totalAmount,
                   rental.returned[i] ? "Yes" : "No");

            grandTotal += totalAmount;
        }

        printf("-------------------------------------------------------------------------------\n");
        printf("%-83s %.2f\n", "Grand Total:", grandTotal);
        printf("=====================================================================\n");

        printf("\nGrand Total: %.2f\n", grandTotal);
        printf("==================================================================\n");

        if (rental.vehicleCount == MAX_RENTAL_VEHICLES)
        {
            printf("\nMaximum vehicle limit reached.\n");
            break;
        }

        printf("\nAdd another vehicle? (yes/no): ");
        readLine("", choice, sizeof(choice));

        for (int i = 0; choice[i] != '\0'; i++)
        {
            choice[i] = tolower((unsigned char)choice[i]);
        }

        if (strcmp(choice, "n") == 0 || strcmp(choice, "no") == 0)
        {
            break;
        }
    }

    if (rental.vehicleCount == 0)
    {
        printf("\nNo vehicles selected. Rental cancelled.\n");
        return;
    }

    // Save rental in database
    int result = addRentalDb(rental);

    if (result == 1)
    {
        printf("\nRental completed successfully!\n");
    }
    else if (result == 0)
    {
        printf("\nRental could not be created. Please check your details.\n");
    }
    else
    {
        printf("\nAn error occurred while creating the rental.\n");
    }
}

// View rental history
void viewRentalHistory()
{
    Rental results[MAX_RENTALS];

    char userId[20];
    sprintf(userId, "%d", getCurrentUserId());

    int count = filterRentalDb("userId", userId, results, MAX_RENTALS);

    if (count <= 0)
    {
        printf("No rental history found.\n");
        return;
    }

    printf("\n========== RENTAL HISTORY ==========\n");

    for (int i = 0; i < count; i++)
    {
        viewRental(results[i]);
    }
}

// View active rentals
void viewActiveRentals()
{
    Rental results[MAX_RENTALS];

    char userId[20];
    sprintf(userId, "%d", getCurrentUserId());

    int count = filterRentalDb("userId", userId, results, MAX_RENTALS);

    if (count <= 0)
    {
        printf("No active rentals found.\n");
        return;
    }

    count = extractActiveRental(results, count);

    if (count == 0)
    {
        printf("No active rentals found.\n");
        return;
    }

    printf("\n========== ACTIVE RENTALS ==========\n");

    for (int i = 0; i < count; i++)
    {
        viewRental(results[i]);
    }
}

// View rental details using rental ID
void viewRentalDetail()
{
    char input[20];
    Rental results[MAX_RENTALS];

    readLine("Enter Rental ID: ", input, sizeof(input));

    if (atoi(input) <= 0)
    {
        printf("Invalid rental ID.\n");
        return;
    }

    int count = filterRentalDb("rentalId", input, results, MAX_RENTALS);

    if (count == -1)
    {
        printf("Unable to fetch rental details.\n");
        return;
    }

    if (count == 0)
    {
        printf("Rental not found.\n");
        return;
    }

    viewRental(results[0]);
}

// Rental filter criteria menu
void filterRental()
{
    int choice;
    char input[100];
    char filterField[30];
    char filterValue[100];

    Rental results[MAX_RENTALS];

    while (1)
    {
        printf("\n========== SEARCH RENTALS ==========\n");
        printf("1. Rental ID\n");
        printf("2. User ID\n");
        printf("3. Starting Date\n");
        printf("4. Status\n");
        printf("0. Back\n");

        readLine("Select filter: ", input, sizeof(input));
        choice = atoi(input);

        if (choice == 0)
            return;

        switch (choice)
        {
            case 1:
                strcpy(filterField, "rentalId");
                break;

            case 2:
                strcpy(filterField, "userId");
                break;

            case 3:
                strcpy(filterField, "startingDate");
                break;

            case 4:
                strcpy(filterField, "status");
                break;

            default:
                printf("Invalid choice. Please try again.\n");
                continue;
        }

        readLine("Enter filter value: ", filterValue, sizeof(filterValue));

        if (filterValue[0] == '\0')
        {
            printf("Filter value cannot be empty.\n");
            continue;
        }

        // Validate rental ID and user ID
        if (choice == 1 || choice == 2)
        {
            if (atoi(filterValue) <= 0)
            {
                printf("Please enter a valid ID.\n");
                continue;
            }
        }

        // Validate rental status
        if (choice == 4)
        {
            formatString(filterValue);

            if (strcmp(filterValue, "Active") != 0 &&
                strcmp(filterValue, "Completed") != 0 &&
                strcmp(filterValue, "Cancelled") != 0)
            {
                printf("Enter Active, Completed, or Cancelled.\n");
                continue;
            }
        }

        int count = filterRentalDb(filterField, filterValue, results, MAX_RENTALS);

        if (count == -1)
        {
            printf("Unable to search rentals.\n");
            continue;
        }

        if (count == 0)
        {
            printf("No matching rentals found.\n");
            continue;
        }

        for (int i = 0; i < count; i++)
        {
            viewRental(results[i]);
        }
    }
}

// View all rentals
void viewAllRentals()
{
    Rental results[MAX_RENTALS];

    int count = viewAllRentalsDb(results, MAX_RENTALS);

    if (count == -1)
    {
        printf("Unable to fetch rentals.\n");
        return;
    }

    if (count == 0)
    {
        printf("No rentals found.\n");
        return;
    }

    printf("\n========== ALL RENTALS ==========\n");

    for (int i = 0; i < count; i++)
    {
        viewRental(results[i]);
    }
}

// Return a vehicle from a rental
void returnRentalVehicle()
{
    char input[20];

    Rental results[MAX_RENTALS];

    printf("\n========== RETURN RENTAL VEHICLE ==========\n");

    readLine("Enter Rental ID: ", input, sizeof(input));

    int rentalId = atoi(input);

    if (rentalId <= 0)
    {
        printf("Invalid rental ID.\n");
        return;
    }

    // Fetch rental details
    char rentalIdString[20];
    sprintf(rentalIdString, "%d", rentalId);

    int count = filterRentalDb(
        "rentalId",
        rentalIdString,
        results,
        MAX_RENTALS
    );

    if (count == -1)
    {
        printf("Unable to fetch rental details.\n");
        return;
    }

    if (count == 0)
    {
        printf("Rental not found.\n");
        return;
    }

    Rental rental = results[0];

    // Ensure customers can only return their own rentals
    if (!isCurrentUserAdmin() && rental.userId != getCurrentUserId())
    {
        printf("Incorrect Rental ID entered. Please try again.\n");
        return;
    }

    if (strcmp(rental.status, "Active") != 0)
    {
        printf("This rental is not active.\n");
        return;
    }

    viewRental(rental);

    readLine("\nEnter Vehicle ID to return: ", input, sizeof(input));

    int vehicleId = atoi(input);

    if (vehicleId <= 0)
    {
        printf("Invalid vehicle ID.\n");
        return;
    }

    int result = returnRentalVehicleDb(rentalId, vehicleId);

    if (result == -1)
    {
        printf("An error occurred while returning the vehicle.\n");
    }
    else if (result == 0)
    {
        printf("Vehicle could not be returned.\n");
    }
    else if (result == 1)
    {
        printf("Other vehicles are still part of this active rental.\n");
    }
    else if (result == 2)
    {
        printf("Rental completed successfully!\n");

        viewInvoiceDb(rental);

        if (rental.grandTotal > 0)
        {
            processPayment(rental.grandTotal);
        }
        else
        {
            printf("\nNo payment is required.\n");
        }
    }
}

// Cancel an active rental
void cancelRental()
{
    char input[20];

    Rental results[MAX_RENTALS];

    printf("\n========== CANCEL RENTAL ==========\n");

    readLine("Enter Rental ID: ", input, sizeof(input));

    int rentalId = atoi(input);

    if (rentalId <= 0)
    {
        printf("Invalid rental ID.\n");
        return;
    }

    // Fetch rental details
    char rentalIdString[20];
    sprintf(rentalIdString, "%d", rentalId);

    int count = filterRentalDb("rentalId", rentalIdString, results, MAX_RENTALS);

    if (count == -1)
    {
        printf("Unable to fetch rental details.\n");
        return;
    }

    if (count == 0)
    {
        printf("Rental not found.\n");
        return;
    }

    Rental rental = results[0];

    // Ensure customers can only cancel their own rentals
    if (!isCurrentUserAdmin() && rental.userId != getCurrentUserId())
    {
        printf("Incorrect Rental ID entered. Please try again.\n");
        return;
    }

    // Only active rentals can be cancelled
    if (strcmp(rental.status, "Active") != 0)
    {
        printf("This rental cannot be cancelled because it is not active.\n");
        return;
    }

    viewRental(rental);

    int result = cancelRentalDb(rental);

    if (result == -1)
    {
        printf("An error occurred while cancelling the rental.\n");
    }
    else if (result == 0)
    {
        printf("Rental could not be cancelled.\n");
    }
    else if (result == 1)
    {
        printf("\nRental cancelled successfully!\n");

        // Fetch updated rental details
        count = filterRentalDb("rentalId", rentalIdString, results, MAX_RENTALS);

        if (count <= 0)
        {
            printf("Unable to retrieve updated rental details.\n");
            return;
        }

        rental = results[0];

        // Display updated invoice
        viewInvoiceDb(rental);

        // Process payment if amount is greater than zero
        if (rental.grandTotal > 0)
        {
            processPayment(rental.grandTotal);
        }
        else
        {
            printf("\nNo payment is required.\n");
        }
    }
}
