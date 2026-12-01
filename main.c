
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <ctype.h>

#include "./struct.c"
#include "./env.h"
#include "./Portal/user.c"
#include "./Portal/rental.c"
#include "./Portal/vehicle.c"

// Admin menu
void adminMenu()
{
    char input[20];
    int choice;

    while (1)
    {
        printf("\n========== ADMIN MENU ==========\n");
        printf("1. Add Vehicle\n");
        printf("2. View All Vehicles\n");
        printf("3. Search Vehicles\n");
        printf("4. Update Vehicle\n");
        printf("5. Delete Vehicle\n");
        printf("6. Send Vehicle for Maintenance\n");
        printf("7. Return Vehicle from Maintenance\n");
        printf("8. View Profile\n");
        printf("9. Edit Username\n");
        printf("10. Edit Password\n");
        printf("11. View Rental Details\n");
        printf("12. View All Rentals\n");
        printf("13. Search Rentals\n");
        printf("14. View Customer Rental History\n");
        printf("15. View Active Rentals\n");
        printf("16. Cancel Rental\n");
        printf("0. Logout\n");

        readLine("Enter your choice: ", input, sizeof(input));
        choice = atoi(input);

        switch (choice)
        {
        case 1:
            addVehicle();
            break;

        case 2:
            viewVehicle();
            break;

        case 3:
            filterVehicle();
            break;

        case 4:
            updateVehicle();
            break;

        case 5:
            deleteVehicle();
            break;

        case 6:
            sendVehicleForMaintenance();
            break;

        case 7:
            returnVehicleFromMaintenance();
            break;

        case 8:
            viewProfile();
            break;

        case 9:
            editUsername();
            break;

        case 10:
            editPassword();
            break;

        case 11:
            viewRentalDetail();
            break;

        case 12:
            viewAllRentals();
            break;

        case 13:
            filterRental();
            break;

        case 14:
            viewRentalHistory();
            break;

        case 15:
            viewActiveRentals();
            break;

        case 16:
            cancelRental();
            break;

        case 0:
            logout();
            return;

        default:
            printf("Invalid choice. Please try again.\n");
        }
    }
}

// Customer menu
void customerMenu()
{
    char input[20];
    int choice;

    while (1)
    {
        printf("\n========== CUSTOMER MENU ==========\n");
        printf("1. View Available Vehicles\n");
        printf("2. Search Vehicles\n");
        printf("3. Add Rental\n");
        printf("4. View Rental History\n");
        printf("5. View Active Rentals\n");
        printf("6. View Profile\n");
        printf("7. Edit Username\n");
        printf("8. Edit Password\n");
        printf("9. Return Rental Vehicle\n");
        printf("10. Cancel Rental\n");
        printf("0. Logout\n");

        readLine("Enter your choice: ", input, sizeof(input));
        choice = atoi(input);

        switch (choice)
        {
        case 1:
            viewAvailableVehicle();
            break;

        case 2:
            filterVehicle();
            break;

        case 3:
            addRental();
            break;

        case 4:
            viewRentalHistory();
            break;

        case 5:
            viewActiveRentals();
            break;

        case 6:
            viewProfile();
            break;

        case 7:
            editUsername();
            break;

        case 8:
            editPassword();
            break;

        case 9:
            returnRentalVehicle();
            break;

        case 10:
            cancelRental();
            break;

        case 0:
            logout();
            return;

        default:
            printf("Invalid choice. Please try again.\n");
        }
    }
}

// Main function
int main()
{
    char input[20];
    int choice;

    while (1)
    {
        // Check whether a user is already logged in
        if (getCurrentUserId() != -1)
        {
            if (isCurrentUserAdmin())
            {
                adminMenu();
            }
            else
            {
                customerMenu();
            }

            continue;
        }

        printf("\n====================================\n");
        printf("     VEHICLE RENTAL MANAGEMENT\n");
        printf("====================================\n");
        printf("1. Customer Login\n");
        printf("2. Admin Login\n");
        printf("3. Register Customer\n");
        printf("0. Exit\n");

        readLine("Enter your choice: ", input, sizeof(input));
        choice = atoi(input);

        switch (choice)
        {
        case 1:
            loginCustomer();
            break;

        case 2:
            loginAdmin();
            break;

        case 3:
            registerCustomer();
            break;

        case 0:
            printf("Thank you for using VRental!\n");
            return 0;

        default:
            printf("Invalid choice. Please try again.\n");
        }
    }

    return 0;
}