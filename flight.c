#include <pthread.h>    
#include <stdio.h>      
#include <unistd.h>     
#include <stdlib.h>     
#include <sys/ipc.h>    
#include <sys/shm.h>    
#include <string.h>     
#include <sys/sem.h>    
#include <signal.h>     
#include "common.h"     

// Mutex for thread-level synchronization
pthread_mutex_t lock_mutex;

// Global shared memory pointer and identifiers
SharedData *data;   // pointer to shared memory
int id, semid;      // flight ID and semaphore ID

// Thread function to update delay and gate
void* update_delay(void* arg) 
{
    // Semaphore operations (process-level locking)
    struct sembuf lock = {0, -1, 0};    // wait (lock)
    struct sembuf unlock = {0, 1, 0};   // signal (unlock)

    for(int i = 0; i < 5; i++) 
    {
        semop(semid, &lock, 1);            // lock shared memory (process level)
        pthread_mutex_lock(&lock_mutex);   // lock for threads

        data->flights[id-1].gate = id;     // assign gate = flight id
        data->flights[id-1].delay = rand() % 10; // random delay

        pthread_mutex_unlock(&lock_mutex); // unlock thread
        semop(semid, &unlock, 1);          // unlock process

        sleep(2);  // simulate time delay
    }

    return NULL;   // thread exit
}

// Thread function to update status based on delay
void* update_status(void* arg) 
{
    struct sembuf lock = {0, -1, 0};
    struct sembuf unlock = {0, 1, 0};

    for(int i = 0; i < 5; i++) 
    {
        semop(semid, &lock, 1);            // lock shared memory
        pthread_mutex_lock(&lock_mutex);   // lock mutex

        // update status based on delay value
        if(data->flights[id-1].delay > 5)
            strcpy(data->flights[id-1].status, "Delayed");
        else
            strcpy(data->flights[id-1].status, "On Time");

        pthread_mutex_unlock(&lock_mutex); // unlock mutex
        semop(semid, &unlock, 1);          // unlock semaphore

        sleep(2);  // simulate processing delay
    }

    return NULL;
}

// Signal handler for SIGUSR1 (custom signal)
void handle_sigusr1(int sig) 
{
    printf("Flight received emergency signal!\n");
}

int main(int argc, char *argv[]) 
{
    signal(SIGUSR1, handle_sigusr1); // register signal handler

    // Read arguments passed from main controller
    id = atoi(argv[1]);          // flight ID
    int shmid = atoi(argv[2]);   // shared memory ID
    semid = atoi(argv[3]);       // semaphore ID

    // Attach shared memory
    data = (SharedData *) shmat(shmid, NULL, 0);

    printf("Flight %d started (PID=%d)\n", id, getpid());
    
    srand(getpid());  // seed random generator (different for each process)
    
    pthread_mutex_init(&lock_mutex, NULL); // initialize mutex

    pthread_t t1, t2; // thread identifiers

    // Create threads
    pthread_create(&t1, NULL, update_delay, NULL);
    pthread_create(&t2, NULL, update_status, NULL);

    // Wait for threads to finish
    pthread_join(t1, NULL);
    pthread_join(t2, NULL);

    pthread_mutex_destroy(&lock_mutex); // destroy mutex

    printf("Flight %d exiting...\n", id);

    return 0;
}
