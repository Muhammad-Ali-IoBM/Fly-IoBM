#define MAX_BAGS 200
#define MAX_WEIGHT 23.0    // weight limit for one bag, in kg
#define FIRST_TAG 1001     // tag number given to the very first bag

// Baggage status numbers used in the checks (see statusNames)
#define IN_TRANSIT 2
#define ARRIVED 3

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

struct Baggage bags[MAX_BAGS];
int bagCount = 0;

// Names for the baggage status numbers 0 to 3
char statusNames[4][20] = {"Checked-in", "Loaded", "In transit", "Arrived"};

// ==================== INPUT ====================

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

// ==================== FINDING BAGS ====================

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

// ==================== SAVING AND LOADING BAGGAGE ====================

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
