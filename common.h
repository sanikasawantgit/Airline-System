#ifndef COMMON_H
#define COMMON_H

#define MAX_FLIGHTS 2
// Constant defining number of flights in the system


// Structure for each flight
typedef struct 
{
    int flight_id;     // Unique ID of the flight
    int gate;          // Assigned gate number
    int delay;         // Delay time (in minutes or units)
    char status[20];   // Flight status ("Waiting", "On Time", "Delayed")
} Flight;

// Structure for full system (shared in shared memory)
typedef struct 
{
    Flight flights[MAX_FLIGHTS];  
    // Array of flight structures stored in shared memory
    // Allows multiple processes to access/update flight data
} SharedData;

#endif
