// Fly IoBM
// Airline Management System with Ticket and Baggage Tracker

#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <stdlib.h>
#include <time.h>

#define STAFF_PIN 9999     // PIN for the staff menu
#define ORIGIN "Karachi"   // every flight departs from here
#define MAX_FLIGHTS 100
#define MAX_TICKETS 500
#define FIRST_TICKET 501   // ticket number given to the very first ticket
#define MAX_BAGS 200
#define MAX_WEIGHT 23.0    // weight limit for one bag, in kg
#define FIRST_TAG 1001     // tag number given to the very first bag

// Flight status numbers used in the checks (see flightStatusNames)
#define DEPARTED 2
#define LANDED 3           // 3 = landed on time, 4 = landed late

// Baggage status numbers used in the checks (see statusNames)
#define IN_TRANSIT 2
#define ARRIVED 3

// Structure to store flight information
struct Flight
{
    int flightNumber;
    char destination[50];
    char date[20];
    char time[20];
    int seats;             // seats left
    int status;            // position in flightStatusNames, 0 to 4
};

// Structure to store ticket information
struct Ticket
{
    int ticketNumber;
    char passengerName[50];
    char passportNumber[20];
    int flightNumber;
    int cancelled;         // 0 = active, 1 = cancelled
    int verificationCode;  // 5-digit code to log in, cancel and check in bags
};

// Structure to store baggage information
struct Baggage
{
    int tagNumber;
    int ticketNumber;
    char passengerName[50];
    int flightNumber;
    float weight;
    int status;            // position in statusNames, 0 to 3
};

// Global arrays
struct Flight flights[MAX_FLIGHTS];
int flightCount = 0;

struct Ticket tickets[MAX_TICKETS];
int ticketCount = 0;

struct Baggage bags[MAX_BAGS];
int bagCount = 0;

// Names for the flight status numbers 0 to 4
char flightStatusNames[5][20] = {"Scheduled", "Delayed", "Departed",
                                 "Landed on time", "Landed late"};

// Names for the baggage status numbers 0 to 3
char statusNames[4][20] = {"Checked-in", "Loaded", "In transit", "Arrived"};

// ==================== INPUT AND CHECKS ====================

// Read a whole number. Keeps asking until the user types one
int readNumber(char message[])
{
    char input[100];
    int number;
    char extra;

    while(1)
    {
        printf("%s", message);

        if(fgets(input, 100, stdin) == NULL)
            return 0;

        // sscanf returns 1 only if the line has a number and nothing after it
        if(sscanf(input, "%d %c", &number, &extra) == 1)
            return number;

        printf("Please enter a valid number.\n");
    }
}

// Read a decimal number, such as 22.5, the same way
float readWeight(char message[])
{
    char input[100];
    float number;
    char extra;

    while(1)
    {
        printf("%s", message);

        if(fgets(input, 100, stdin) == NULL)
            return 0;

        if(sscanf(input, "%f %c", &number, &extra) == 1)
            return number;

        printf("Please enter a valid weight.\n");
    }
}

// Read a line of text, including spaces
void readText(char message[], char text[], int size)
{
    int length, c;

    printf("%s", message);

    if(fgets(text, size, stdin) == NULL)
    {
        text[0] = '\0';
        return;
    }

    length = strlen(text);

    if(length > 0 && text[length - 1] == '\n')
    {
        text[length - 1] = '\0';   // remove the Enter key at the end
    }
    else
    {
        // Text was too long, so throw away the rest of the line
        while((c = getchar()) != '\n' && c != EOF)
            ;
    }
}

// Compare two names, ignoring capital letters. Returns 1 if same, 0 if not
int sameName(char a[], char b[])
{
    int i = 0;

    while(a[i] != '\0' && b[i] != '\0')
    {
        if(tolower(a[i]) != tolower(b[i]))
            return 0;
        i++;
    }

    return a[i] == b[i];   // both must end at the same place
}

// Check a date like 25/12/2026. Returns 1 if valid, 0 if not
int validDate(char date[])
{
    int day, month, year;
    int daysInMonth[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};

    if(strlen(date) != 10 || date[2] != '/' || date[5] != '/')
        return 0;

    if(sscanf(date, "%d/%d/%d", &day, &month, &year) != 3)
        return 0;

    if(year < 2000 || year > 2100 || month < 1 || month > 12)
        return 0;

    // February has 29 days in a leap year
    if((year % 4 == 0 && year % 100 != 0) || year % 400 == 0)
        daysInMonth[1] = 29;

    return day >= 1 && day <= daysInMonth[month - 1];
}

// Check a 24-hour time like 18:45. Returns 1 if valid, 0 if not
int validTime(char time[])
{
    int hour, minute;

    if(strlen(time) != 5 || time[2] != ':')
        return 0;

    if(sscanf(time, "%d:%d", &hour, &minute) != 2)
        return 0;

    return hour >= 0 && hour <= 23 && minute >= 0 && minute <= 59;
}

// ==================== FINDING RECORDS ====================

// Find a flight by its number. Returns its position in the array, or -1
int findFlight(int number)
{
    for(int i = 0; i < flightCount; i++)
    {
        if(flights[i].flightNumber == number)
            return i;
    }

    return -1;
}

// Find a ticket by its number. Returns its position in the array, or -1
int findTicket(int number)
{
    for(int i = 0; i < ticketCount; i++)
    {
        if(tickets[i].ticketNumber == number)
            return i;
    }

    return -1;
}

// Find a bag by its tag. Returns its position in the array, or -1
int findBag(int tag)
{
    for(int i = 0; i < bagCount; i++)
    {
        if(bags[i].tagNumber == tag)
            return i;
    }

    return -1;
}

// Find a passport's current booking: an active ticket on a flight that has
// not landed yet. Returns its position in the array, or -1
int findBooking(char passport[])
{
    for(int i = 0; i < ticketCount; i++)
    {
        int f = findFlight(tickets[i].flightNumber);

        if(sameName(tickets[i].passportNumber, passport) &&
           tickets[i].cancelled == 0 && f != -1 && flights[f].status < LANDED)
            return i;
    }

    return -1;
}

// Returns 1 if the ticket has any bags, 0 if not
int ticketHasBags(int ticketNumber)
{
    for(int i = 0; i < bagCount; i++)
    {
        if(bags[i].ticketNumber == ticketNumber)
            return 1;
    }

    return 0;
}

// Ask for a ticket number and its verification code.
// Returns the ticket's position in the array if they match, or -1
int checkTicketAndCode()
{
    int t = findTicket(readNumber("\nEnter your ticket number: "));
    int code = readNumber("Enter your verification code: ");

    // Both must be right, and the code must belong to that ticket
    if(t != -1 && tickets[t].verificationCode == code)
        return t;

    return -1;
}

// ==================== SAVING AND LOADING FILES ====================

// Save flight records to a file
void saveFlights()
{
    FILE *file = fopen("flights.dat", "wb");

    if(file == NULL)
    {
        printf("\nError opening file!\n");
        return;
    }

    fwrite(&flightCount, sizeof(int), 1, file);
    fwrite(flights, sizeof(struct Flight), flightCount, file);

    fclose(file);
}

// Load flight records from a file
void loadFlights()
{
    FILE *file = fopen("flights.dat", "rb");
    int count;

    if(file == NULL)
    {
        printf("\nNo saved flight records found.\n");
        return;
    }

    if(fread(&count, sizeof(int), 1, file) != 1 ||
       count < 0 || count > MAX_FLIGHTS)
    {
        printf("\nInvalid flight file!\n");
        fclose(file);
        return;
    }

    if(fread(flights, sizeof(struct Flight), count, file) != count)
    {
        printf("\nError reading flight records!\n");
        fclose(file);
        return;
    }

    fclose(file);
    flightCount = count;

    printf("\nFlight records loaded successfully!\n");
}

// Save ticket records to a file
void saveTickets()
{
    FILE *file = fopen("tickets.dat", "wb");

    if(file == NULL)
    {
        printf("\nError opening ticket file! Records not saved.\n");
        return;
    }

    fwrite(&ticketCount, sizeof(int), 1, file);
    fwrite(tickets, sizeof(struct Ticket), ticketCount, file);

    fclose(file);
}

// Load ticket records from a file
void loadTickets()
{
    FILE *file = fopen("tickets.dat", "rb");
    int count;

    if(file == NULL)
    {
        printf("\nNo saved ticket records found.\n");
        return;
    }

    if(fread(&count, sizeof(int), 1, file) != 1 ||
       count < 0 || count > MAX_TICKETS)
    {
        printf("\nInvalid ticket file!\n");
        fclose(file);
        return;
    }

    if(fread(tickets, sizeof(struct Ticket), count, file) != count)
    {
        printf("\nError reading ticket records!\n");
        fclose(file);
        return;
    }

    fclose(file);
    ticketCount = count;

    printf("\nTicket records loaded successfully!\n");
}

// Save baggage records to a file
void saveBags()
{
    FILE *file = fopen("baggage.dat", "wb");

    if(file == NULL)
    {
        printf("\nError opening baggage file! Records not saved.\n");
        return;
    }

    fwrite(&bagCount, sizeof(int), 1, file);
    fwrite(bags, sizeof(struct Baggage), bagCount, file);

    fclose(file);
}

// Load baggage records from a file
void loadBags()
{
    FILE *file = fopen("baggage.dat", "rb");
    int count;

    if(file == NULL)
    {
        printf("\nNo saved baggage records found.\n");
        return;
    }

    if(fread(&count, sizeof(int), 1, file) != 1 ||
       count < 0 || count > MAX_BAGS)
    {
        printf("\nInvalid baggage file!\n");
        fclose(file);
        return;
    }

    if(fread(bags, sizeof(struct Baggage), count, file) != count)
    {
        printf("\nError reading baggage records!\n");
        fclose(file);
        return;
    }

    fclose(file);
    bagCount = count;

    printf("\nBaggage records loaded successfully!\n");
}

// ==================== FLIGHT MANAGEMENT ====================

// Total seats on a flight = seats left + active tickets
int totalSeats(int i)
{
    int total = flights[i].seats;

    for(int t = 0; t < ticketCount; t++)
    {
        if(tickets[t].flightNumber == flights[i].flightNumber &&
           tickets[t].cancelled == 0)
            total++;
    }

    return total;
}

// Display one flight
void displayOneFlight(int i)
{
    printf("\nFlight Number: %d", flights[i].flightNumber);
    printf("\nFrom: %s", ORIGIN);
    printf("\nDestination: %s", flights[i].destination);
    printf("\nDate: %s", flights[i].date);
    printf("\nTime: %s", flights[i].time);

    // Seats only matter while the flight can still be booked
    if(flights[i].status >= DEPARTED)
        printf("\nAvailable Seats: Booking closed");
    else
        printf("\nAvailable Seats: %d out of %d", flights[i].seats, totalSeats(i));

    printf("\nFlight Status: %s\n", flightStatusNames[flights[i].status]);
    printf("---------------------------------\n");
}

// Display all flights
void displayFlights()
{
    if(flightCount == 0)
    {
        printf("\nNo flights available.\n");
        return;
    }

    printf("\n========== FLIGHT LIST ==========\n");

    for(int i = 0; i < flightCount; i++)
        displayOneFlight(i);
}

// Flight board for visitors
// landed = 0 shows current flights, landed = 1 shows flights that have landed
void showBoard(int landed)
{
    int found = 0;

    // Seats are only shown for current flights
    if(landed == 0)
    {
        printf("\n===== Current Flights from %s =====\n", ORIGIN);
        printf("\nFLIGHT     DESTINATION          SEATS LEFT   STATUS\n");
    }
    else
    {
        printf("\n===== Past Flights from %s =====\n", ORIGIN);
        printf("\nFLIGHT     DESTINATION          STATUS\n");
    }

    printf("-------------------------------------------------------\n");

    for(int i = 0; i < flightCount; i++)
    {
        // LANDED or more means the flight has landed
        if((landed == 0 && flights[i].status < LANDED) ||
           (landed == 1 && flights[i].status >= LANDED))
        {
            // %-20.20s prints at most 20 letters, so the columns stay in line
            printf("%-10d %-20.20s ", flights[i].flightNumber,
                   flights[i].destination);

            // A departed flight cannot be booked, so its seats are not shown
            if(landed == 0 && flights[i].status == DEPARTED)
                printf("%-12s ", "Closed");
            else if(landed == 0)
                printf("%4d / %-5d ", flights[i].seats, totalSeats(i));

            printf("%s\n", flightStatusNames[flights[i].status]);
            found++;
        }
    }

    if(found == 0)
        printf("No flights to show.\n");
}

// Search for flights by number or destination
void searchFlight()
{
    int choice, i, found = 0;
    char destination[50];

    choice = readNumber("\nSearch by: 1 = Flight number, 2 = Destination: ");

    if(choice == 1)
    {
        i = findFlight(readNumber("Enter flight number: "));

        if(i != -1)
        {
            displayOneFlight(i);
            found++;
        }
    }
    else if(choice == 2)
    {
        readText("Enter destination: ", destination, 50);

        for(i = 0; i < flightCount; i++)
        {
            if(sameName(flights[i].destination, destination))
            {
                displayOneFlight(i);
                found++;
            }
        }
    }
    else
    {
        printf("Invalid choice!\n");
        return;
    }

    if(found == 0)
        printf("No flight found.\n");
}

// Add a new flight
void addFlight()
{
    struct Flight newFlight;

    if(flightCount >= MAX_FLIGHTS)
    {
        printf("\nFlight storage is full!\n");
        return;
    }

    newFlight.flightNumber = readNumber("\nEnter flight number: ");

    if(newFlight.flightNumber <= 0)
    {
        printf("Flight number must be more than 0. Flight not added.\n");
        return;
    }

    if(findFlight(newFlight.flightNumber) != -1)
    {
        printf("This flight number already exists!\n");
        return;
    }

    readText("Enter destination: ", newFlight.destination, 50);

    if(newFlight.destination[0] == '\0')
    {
        printf("Destination cannot be empty. Flight not added.\n");
        return;
    }

    // Flights already depart from here, so it cannot be the destination
    if(sameName(newFlight.destination, ORIGIN))
    {
        printf("Flights depart from %s, so it cannot be the destination. "
               "Flight not added.\n", ORIGIN);
        return;
    }

    // Keep asking until the date is correct. An empty line cancels
    readText("Enter date (DD/MM/YYYY): ", newFlight.date, 20);
    while(validDate(newFlight.date) == 0)
    {
        if(newFlight.date[0] == '\0')
        {
            printf("No date entered. Flight not added.\n");
            return;
        }

        printf("Invalid date! Example: 05/01/2027\n");
        readText("Enter date (DD/MM/YYYY): ", newFlight.date, 20);
    }

    // Same for the time
    readText("Enter time (HH:MM, 24-hour): ", newFlight.time, 20);
    while(validTime(newFlight.time) == 0)
    {
        if(newFlight.time[0] == '\0')
        {
            printf("No time entered. Flight not added.\n");
            return;
        }

        printf("Invalid time! Example: 09:30 or 18:45\n");
        readText("Enter time (HH:MM, 24-hour): ", newFlight.time, 20);
    }

    newFlight.seats = readNumber("Enter available seats: ");

    if(newFlight.seats < 0)
    {
        printf("Seats cannot be negative. Flight not added.\n");
        return;
    }

    newFlight.status = 0;   // every new flight starts as Scheduled

    printf("\nFlight %d to %s, %s at %s, %d seats\n",
           newFlight.flightNumber, newFlight.destination,
           newFlight.date, newFlight.time, newFlight.seats);

    if(readNumber("Save this flight? 1 = Yes, 0 = No: ") != 1)
    {
        printf("Flight not saved.\n");
        return;
    }

    flights[flightCount] = newFlight;
    flightCount++;

    printf("\nFlight added successfully!\n");
    saveFlights();
}

// Change the status of a flight
void updateFlightStatus()
{
    int f, choice;

    f = findFlight(readNumber("\nEnter flight number: "));

    if(f == -1)
    {
        printf("Flight not found.\n");
        return;
    }

    displayOneFlight(f);

    for(int i = 0; i < 5; i++)
        printf("%d. %s\n", i + 1, flightStatusNames[i]);

    choice = readNumber("Enter new status (0 to go back): ");

    if(choice == 0)
        return;

    if(choice < 1 || choice > 5)
    {
        printf("Invalid choice! Status not changed.\n");
        return;
    }

    flights[f].status = choice - 1;
    printf("\nFlight %d is now: %s\n", flights[f].flightNumber,
           flightStatusNames[flights[f].status]);
    saveFlights();
}

// ==================== TICKET MANAGEMENT ====================

// Print the border line used on boarding passes and baggage tags
void printLine()
{
    printf("+------------------------------------------------------------------+\n");
}

// Display one ticket, with its flight details
void displayTicket(int i)
{
    int f = findFlight(tickets[i].flightNumber);

    printf("\nTicket Number: %d", tickets[i].ticketNumber);
    printf("\nPassenger: %s", tickets[i].passengerName);
    printf("\nPassport Number: %s", tickets[i].passportNumber);
    printf("\nFlight Number: %d", tickets[i].flightNumber);

    if(f != -1)
    {
        printf("\nFrom: %s", ORIGIN);
        printf("\nDestination: %s", flights[f].destination);
        printf("\nDate: %s", flights[f].date);
        printf("\nTime: %s", flights[f].time);
    }

    if(tickets[i].cancelled == 1)
        printf("\nStatus: Cancelled\n");
    else
        printf("\nStatus: Active\n");

    printf("---------------------------------\n");
}

// Print a ticket as a boarding pass, with its bags
void printBoardingPass(int i)
{
    int f = findFlight(tickets[i].flightNumber);

    printf("\n");
    printLine();
    if(tickets[i].cancelled == 1)
        printf("| FLY IOBM                                     *** CANCELLED ***   |\n");
    else
        printf("| FLY IOBM                                         BOARDING PASS   |\n");
    printLine();

    // %-50s fills the text to 50 characters, so the right border lines up
    printf("| Passenger   : %-50s |\n", tickets[i].passengerName);
    printf("| Passport    : %-50s |\n", tickets[i].passportNumber);
    printf("| Ticket      : %-50d |\n", tickets[i].ticketNumber);
    printf("| Flight      : %-50d |\n", tickets[i].flightNumber);

    if(f != -1)
    {
        printf("| From        : %-50s |\n", ORIGIN);
        printf("| Destination : %-50s |\n", flights[f].destination);
        printf("| Date        : %-50s |\n", flights[f].date);
        printf("| Time        : %-50s |\n", flights[f].time);
        printf("| Status      : %-50s |\n", flightStatusNames[flights[f].status]);
    }

    printLine();

    for(int b = 0; b < bagCount; b++)
    {
        if(bags[b].ticketNumber == tickets[i].ticketNumber)
        {
            printf("| Bag %-7d : %4.1f kg, %-41s |\n", bags[b].tagNumber,
                   bags[b].weight, statusNames[bags[b].status]);
        }
    }

    if(ticketHasBags(tickets[i].ticketNumber) == 0)
        printf("| No bags checked in                                               |\n");

    printLine();

    if(tickets[i].cancelled == 0 && f != -1 && flights[f].status < DEPARTED)
        printf("Thank you for flying from %s with Fly IoBM. Enjoy %s!\n",
               ORIGIN, flights[f].destination);
}

// Make a random 5-digit code, from 10000 to 99999.
// rand() can be as small as 32767 on Windows, so the code is built one digit at a time
int makeVerificationCode()
{
    int code = rand() % 9 + 1;          // first digit: 1 to 9, never 0

    for(int i = 0; i < 4; i++)
        code = code * 10 + rand() % 10;  // four more digits: 0 to 9

    return code;
}

// Book a ticket and take one seat from the flight
void bookTicket()
{
    struct Ticket newTicket;
    int f, b;

    if(ticketCount >= MAX_TICKETS)
    {
        printf("\nTicket storage is full!\n");
        return;
    }

    f = findFlight(readNumber("\nEnter flight number: "));

    if(f == -1)
    {
        printf("Flight not found.\n");
        return;
    }

    displayOneFlight(f);

    // Only Scheduled (0) and Delayed (1) flights can be booked
    if(flights[f].status >= DEPARTED)
    {
        printf("This flight has already departed. Booking is closed.\n");
        return;
    }

    if(flights[f].seats <= 0)
    {
        printf("Sorry, this flight is full.\n");
        return;
    }

    readText("Enter passenger name: ", newTicket.passengerName, 50);
    if(newTicket.passengerName[0] == '\0')
    {
        printf("Name cannot be empty. Ticket not booked.\n");
        return;
    }

    readText("Enter passport number: ", newTicket.passportNumber, 20);
    if(newTicket.passportNumber[0] == '\0')
    {
        printf("Passport number cannot be empty. Ticket not booked.\n");
        return;
    }

    // One passport can only have one booking at a time
    b = findBooking(newTicket.passportNumber);
    if(b != -1)
    {
        printf("\nThis passport has already booked a seat on flight %d.\n",
               tickets[b].flightNumber);
        printf("Ticket not booked.\n");
        return;
    }

    // Tickets are never deleted, so the count always gives a new number
    newTicket.ticketNumber = FIRST_TICKET + ticketCount;
    newTicket.flightNumber = flights[f].flightNumber;
    newTicket.cancelled = 0;
    newTicket.verificationCode = makeVerificationCode();

    tickets[ticketCount] = newTicket;
    ticketCount++;
    flights[f].seats--;

    printf("\nTicket booked! Ticket number: %d\n", newTicket.ticketNumber);
    printf("Your verification code: %d\n", newTicket.verificationCode);
    printf("Keep this code private. You need it to log in, cancel your ticket and check in bags.\n");
    printf("You are now a passenger. Log in with your ticket number and verification code.\n");

    // Seats changed too, so save both files
    saveTickets();
    saveFlights();
}

// Cancel the logged-in passenger's ticket and give the seat back to the flight
void cancelTicket(int i)
{
    int f;

    displayTicket(i);

    // Stops the same seat from being returned twice
    if(tickets[i].cancelled == 1)
    {
        printf("This ticket is already cancelled.\n");
        return;
    }

    f = findFlight(tickets[i].flightNumber);

    if(f != -1 && flights[f].status >= DEPARTED)
    {
        printf("This flight has already departed, so the ticket cannot be cancelled.\n");
        return;
    }

    // A ticket with checked-in bags cannot be cancelled
    if(ticketHasBags(tickets[i].ticketNumber) == 1)
    {
        printf("This ticket has checked-in bags, so it cannot be cancelled.\n");
        return;
    }

    // Cancelling cannot be undone, so the ticket number and code are asked again
    if(checkTicketAndCode() != i)
    {
        printf("Ticket number and verification code do not match.\n");
        printf("Ticket not cancelled.\n");
        return;
    }

    if(readNumber("Cancel this ticket? 1 = Yes, 0 = No: ") != 1)
    {
        printf("Ticket not cancelled.\n");
        return;
    }

    tickets[i].cancelled = 1;

    if(f != -1)
        flights[f].seats++;

    printf("\nTicket cancelled.\n");

    saveTickets();
    saveFlights();
}

// View all tickets of a passenger
void viewTicketsByName()
{
    char name[50];
    int found = 0;

    readText("\nEnter passenger name: ", name, 50);

    for(int i = 0; i < ticketCount; i++)
    {
        if(sameName(tickets[i].passengerName, name))
        {
            displayTicket(i);
            found++;
        }
    }

    if(found == 0)
        printf("No tickets found for this passenger.\n");
    else
        printf("%d ticket(s) found.\n", found);
}

// ==================== BAGGAGE MANAGEMENT ====================

// Display one bag
void displayBag(int i)
{
    printf("\nTag Number: %d", bags[i].tagNumber);
    printf("\nTicket Number: %d", bags[i].ticketNumber);
    printf("\nPassenger: %s", bags[i].passengerName);
    printf("\nFlight Number: %d", bags[i].flightNumber);
    printf("\nWeight: %.1f kg", bags[i].weight);
    printf("\nStatus: %s\n", statusNames[bags[i].status]);
    printf("---------------------------------\n");
}

// Print the tag that goes on the bag
void printBagTag(int i)
{
    int f = findFlight(bags[i].flightNumber);

    printf("\n");
    printLine();
    printf("| FLY IOBM                                           BAGGAGE TAG   |\n");
    printLine();
    printf("| Tag Number  : %-50d |\n", bags[i].tagNumber);
    printf("| Passenger   : %-50s |\n", bags[i].passengerName);
    printf("| Flight      : %-50d |\n", bags[i].flightNumber);
    printf("| From        : %-50s |\n", ORIGIN);

    if(f != -1)
        printf("| Going to    : %-50s |\n", flights[f].destination);

    printf("| Weight      : %4.1f kg                                            |\n",
           bags[i].weight);
    printLine();
    printf("Keep your tag number to track your bag.\n");
}

// Check in a new bag on the logged-in passenger's ticket
void checkInBag(int t)
{
    struct Baggage newBag;
    int f;

    if(bagCount >= MAX_BAGS)
    {
        printf("\nBaggage storage is full!\n");
        return;
    }

    // The bag must belong to an active ticket
    if(tickets[t].cancelled == 1)
    {
        printf("This ticket is cancelled. Bag not checked in.\n");
        return;
    }

    f = findFlight(tickets[t].flightNumber);

    if(f != -1 && flights[f].status >= DEPARTED)
    {
        printf("This flight has already departed. Baggage check-in is closed.\n");
        return;
    }

    // Checking in a bag locks the ticket, so the ticket number and code are asked again
    if(checkTicketAndCode() != t)
    {
        printf("Ticket number and verification code do not match.\n");
        printf("Bag not checked in.\n");
        return;
    }

    // Copy the passenger and flight details from the ticket
    newBag.ticketNumber = tickets[t].ticketNumber;
    strcpy(newBag.passengerName, tickets[t].passengerName);
    newBag.flightNumber = tickets[t].flightNumber;

    printf("\nWelcome, %s! Checking in a bag for flight %d.\n",
           newBag.passengerName, newBag.flightNumber);
    printf("Weight limit: %.1f kg per bag\n", MAX_WEIGHT);

    newBag.weight = readWeight("Enter weight in kg: ");

    if(newBag.weight <= 0 || newBag.weight > MAX_WEIGHT)
    {
        printf("Weight must be more than 0 and at most %.1f kg. Bag not checked in.\n",
               MAX_WEIGHT);
        return;
    }

    // Bags are never deleted, so the count always gives a new tag number
    newBag.tagNumber = FIRST_TAG + bagCount;
    newBag.status = 0;   // every new bag starts as Checked-in

    bags[bagCount] = newBag;
    bagCount++;

    printf("\nBag checked in!\n");
    printBagTag(bagCount - 1);
    saveBags();
}

// Move a bag to its next status. Stages cannot be skipped or reversed
void updateBagStatus()
{
    int i, f, next;

    i = findBag(readNumber("\nEnter tag number: "));

    if(i == -1)
    {
        printf("Bag not found.\n");
        return;
    }

    displayBag(i);

    // Arrived (3) is the last stage
    if(bags[i].status == ARRIVED)
    {
        printf("This bag has already arrived. Status cannot be changed.\n");
        return;
    }

    next = bags[i].status + 1;
    f = findFlight(bags[i].flightNumber);

    if(f == -1)
    {
        printf("The flight for this bag was not found. Status not changed.\n");
        return;
    }

    // A bag can only be In transit (2) after its flight has departed
    if(next == IN_TRANSIT && flights[f].status < DEPARTED)
    {
        printf("Flight %d has not departed yet, so the bag cannot be In transit.\n",
               flights[f].flightNumber);
        return;
    }

    // A bag can only be Arrived (3) after its flight has landed
    if(next == ARRIVED && flights[f].status < LANDED)
    {
        printf("Flight %d has not landed yet, so the bag cannot be Arrived.\n",
               flights[f].flightNumber);
        return;
    }

    printf("Next status: %s\n", statusNames[next]);

    if(readNumber("Update the bag? 1 = Yes, 0 = No: ") != 1)
    {
        printf("Status not changed.\n");
        return;
    }

    bags[i].status = next;
    printf("\nBag %d is now: %s\n", bags[i].tagNumber,
           statusNames[bags[i].status]);
    saveBags();
}

// Search for one bag using its tag number
void searchBagByTag()
{
    int i = findBag(readNumber("\nEnter tag number: "));

    if(i == -1)
        printf("Bag not found.\n");
    else
        displayBag(i);
}

// Search for all bags of a passenger
void searchBagByName()
{
    char name[50];
    int found = 0;

    readText("\nEnter passenger name: ", name, 50);

    for(int i = 0; i < bagCount; i++)
    {
        if(sameName(bags[i].passengerName, name))
        {
            displayBag(i);
            found++;
        }
    }

    if(found == 0)
        printf("No bags found for this passenger.\n");
    else
        printf("%d bag(s) found.\n", found);
}

// ==================== LOGINS AND MENUS ====================

// Passenger login: ticket number and verification code must match (3 tries).
// Returns the ticket's position in the array, or -1
int passengerLogin()
{
    int t;

    for(int tries = 1; tries <= 3; tries++)
    {
        t = checkTicketAndCode();

        if(t != -1)
        {
            printf("\nWelcome, %s!\n", tickets[t].passengerName);
            return t;
        }

        printf("Ticket number and verification code do not match! Tries left: %d\n",
               3 - tries);
    }

    return -1;
}

// Ask for the staff PIN. Returns 1 if correct, 0 after 3 wrong tries
int staffLogin()
{
    for(int tries = 1; tries <= 3; tries++)
    {
        if(readNumber("\nEnter staff PIN: ") == STAFF_PIN)
            return 1;

        printf("Wrong PIN! Tries left: %d\n", 3 - tries);
    }

    return 0;
}

// Passenger menu: for a passenger who has logged in with ticket t
void passengerMenu(int t)
{
    int choice;

    do
    {
        printf("\n===== PASSENGER MENU =====\n");
        printf("1. View Flights\n");
        printf("2. Search Flight\n");
        printf("3. Cancel Ticket\n");
        printf("4. View My Ticket\n");
        printf("5. Check In Baggage\n");
        printf("6. Track My Bag\n");
        printf("0. Back\n");

        choice = readNumber("Enter your choice: ");

        switch(choice)
        {
            case 1:
                displayFlights();
                break;
            case 2:
                searchFlight();
                break;
            case 3:
                cancelTicket(t);
                break;
            case 4:
                printBoardingPass(t);
                break;
            case 5:
                checkInBag(t);
                break;
            case 6:
                searchBagByTag();
                break;
            case 0:
                break;
            default:
                printf("\nInvalid choice! Try again.\n");
        }

    } while(choice != 0);
}

// Visitor menu: for people without a ticket. They can check flights and book
void visitorMenu()
{
    int choice;

    do
    {
        printf("\n===== VISITOR MENU =====\n");
        printf("All our flights depart from %s.\n", ORIGIN);
        printf("1. Current Flights\n");
        printf("2. Past Flights\n");
        printf("3. Check a Flight\n");
        printf("4. Book Ticket\n");
        printf("0. Back\n");

        choice = readNumber("Enter your choice: ");

        switch(choice)
        {
            case 1:
                showBoard(0);
                break;
            case 2:
                showBoard(1);
                break;
            case 3:
                searchFlight();
                break;
            case 4:
                bookTicket();
                break;
            case 0:
                break;
            default:
                printf("\nInvalid choice! Try again.\n");
        }

    } while(choice != 0);
}

// Staff menu: manages flights, tickets and baggage
void staffMenu()
{
    int choice;

    do
    {
        printf("\n===== STAFF MENU =====\n");
        printf("1. Add Flight\n");
        printf("2. Display Flights\n");
        printf("3. Update Flight Status\n");
        printf("4. Update Baggage Status\n");
        printf("5. Find Tickets by Passenger Name\n");
        printf("6. Find Bags by Passenger Name\n");
        printf("0. Back\n");

        choice = readNumber("Enter your choice: ");

        switch(choice)
        {
            case 1:
                addFlight();
                break;
            case 2:
                displayFlights();
                break;
            case 3:
                updateFlightStatus();
                break;
            case 4:
                updateBagStatus();
                break;
            case 5:
                viewTicketsByName();
                break;
            case 6:
                searchBagByName();
                break;
            case 0:
                break;
            default:
                printf("\nInvalid choice! Try again.\n");
        }

    } while(choice != 0);
}

// ==================== MAIN PROGRAM ====================

// Main program: choose the type of user
int main()
{
    int choice, t;

    // Start the random numbers from the current time, so codes differ every run
    srand(time(NULL));

    // Load previously saved records
    loadFlights();
    loadTickets();
    loadBags();

    do
    {
        printf("\n========== WELCOME TO FLY IOBM ==========\n");
        printf("      From %s, we take you places!\n", ORIGIN);
        printf("=========================================\n");
        printf("Continue as:\n");
        printf("1. Passenger\n");
        printf("2. Visitor\n");
        printf("3. Staff\n");
        printf("0. Exit\n");

        choice = readNumber("Enter your choice: ");

        switch(choice)
        {
            case 1:
                t = passengerLogin();
                if(t != -1)
                    passengerMenu(t);
                break;
            case 2:
                visitorMenu();
                break;
            case 3:
                if(staffLogin() == 1)
                    staffMenu();
                break;
            case 0:
                printf("\nThank you for choosing Fly IoBM. Goodbye!\n");
                break;
            default:
                printf("\nInvalid choice! Try again.\n");
        }

    } while(choice != 0);

    return 0;
}