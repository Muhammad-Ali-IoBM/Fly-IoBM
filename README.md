# Fly IoBM – Airline Management System with Ticket and Baggage Tracker

A terminal program written in C that manages flights, ticket bookings and checked baggage for a small airline. Every flight departs from Karachi.

Semester project for **Programming Fundamentals (PF)**, BS Computer Science, Institute of Business Management (IoBM).
Instructor: **Muhammad Musab**

## Group Members

| Member | Module |
| --- | --- |
| Ibrahim | Main menu and flight management |
| Ansiba Salman | Flight search and ticket management |
| Muhammad Ali | Baggage management |

## Features

**Visitors** (no login needed)
- View current and past flights from Karachi
- Search for a flight by number or destination
- Book a ticket and receive a ticket number and a 5-digit verification code

**Passengers** (log in with ticket number and verification code)
- View flights and search for a flight
- View their boarding pass, with all checked-in bags
- Check in baggage (weight limit 23 kg per bag) and get a printed bag tag
- Track a bag by its tag number
- Cancel their ticket; the seat is returned to the flight
- Cancelling and checking in a bag ask for the ticket number and verification code again

**Staff** (log in with a PIN)
- Add flights, with checks on flight number, destination, date and time
- Update flight status: Scheduled, Delayed, Departed, Landed on time, Landed late
- Update baggage status one stage at a time: Checked-in, Loaded, In transit, Arrived
- Find tickets and bags by passenger name

**Rules the program enforces**
- No booking on full, departed or landed flights
- One active booking per passport
- No cancelling after departure, or while bags are checked in
- A bag can be In transit only after its flight departs, and Arrived only after it lands
- Invalid input (letters instead of numbers, wrong dates or times) is rejected

All records are saved automatically to `flights.dat`, `tickets.dat` and `baggage.dat`, and loaded again when the program starts.

## How to Compile and Run

You need GCC. Open a terminal in the project folder, then run:

```
gcc "Fly IoBM.c" -o FlyIoBM
.\FlyIoBM
```

On macOS or Linux, run `./FlyIoBM` instead.

Keep the three `.dat` files in the same folder as the program. When it starts, you should see "records loaded successfully!" three times.

## Sample Data

The `.dat` files contain sample data: 10 flights, 20 tickets and 43 bags.

| Login | Details |
| --- | --- |
| Staff PIN | `9999` |
| Sample passenger | Ticket `512`, verification code `36357` |

## Files

| File | What it is |
| --- | --- |
| `Fly IoBM.c` | The full source code |
| `flights.dat` | Saved flight records |
| `tickets.dat` | Saved ticket records |
| `baggage.dat` | Saved baggage records |
| `Fly IoBM Project Report.docx` | The project report |

## Concepts Used

Variables and data types, input and output, conditions, loops, arrays and strings, structures, functions and file handling. The program uses only the standard libraries `stdio.h`, `string.h`, `ctype.h`, `stdlib.h` and `time.h`.
