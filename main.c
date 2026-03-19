#include <stdio.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <stdlib.h>
#include <sys/ipc.h>
#include <sys/shm.h>
#include <string.h>
#include <signal.h>
#include <sys/sem.h>
#include "common.h"

int shmid;	// shared memory ID
SharedData *data;	// pointer to shared memory
int semid;		// semaphore ID
int pipefd_global[2];   // pipe file descriptors 


// Signal handler for Ctrl+C (SIGINT)
void handle_sigint(int sig) 
{
    printf("\nSIGINT received. Cleaning up...\n");

    close(pipefd_global[1]);	// close pipe write end

    shmdt(data);		// detach shared memory
    shmctl(shmid, IPC_RMID, NULL);	// remove shared memory

    semctl(semid, 0, IPC_RMID);		// remove semaphore

    printf("Cleanup done. Exiting.\n");

    exit(0);
}

int main() 
{
    signal(SIGINT, handle_sigint); // register signal handler

    printf("Airport Controller Started (PID = %d)\n", getpid());

    // Create Pipe (for Controller → Logger communication)
    int pipefd[2];
    
    if(pipe(pipefd) < 0) 
    {
        perror("Pipe failed");
        exit(1);
    }
    
    // Store pipe globally for signal cleanup
    pipefd_global[0] = pipefd[0];  // read end
    pipefd_global[1] = pipefd[1];  // write end

    // Create Shared Memory
    key_t key = 1234;   // unique key
    shmid = shmget(key, sizeof(SharedData), 0666 | IPC_CREAT);
    
    // Create Semaphore (for synchronization)
    semid = semget(5678, 1, 0666 | IPC_CREAT);

    if(semid < 0) 
    {
      perror("semget failed");
      exit(1);
    }

    // Initialize semaphore to 1 (unlocked state)
    semctl(semid, 0, SETVAL, 1);

    if(shmid < 0) 
    {
        perror("shmget failed");
        exit(1);
    }

    // Attach Shared Memory to process
    SharedData *data = (SharedData *) shmat(shmid, NULL, 0);

    // Initialize flight data
    for(int i = 0; i < MAX_FLIGHTS; i++) 
    {
        data->flights[i].flight_id = i + 1;   // assign ID
        data->flights[i].gate = 0;            // initial gate
        data->flights[i].delay = 0;           // initial delay
        strcpy(data->flights[i].status, "Waiting"); // initial status
    }

    // Create Logger Process
    pid_t pid = fork();

    if(pid == 0) 
    {
        close(pipefd[1]);  // close write end (child reads only)

        char fd[10];
        sprintf(fd, "%d", pipefd[0]);  // pass read fd as argument

        execl("./logger", "logger", fd, NULL); // execute logger program

        perror("exec failed (logger)");
        exit(1);
    }

    // Create Flight Processes (FIRST BLOCK - WITHOUT SEMAPHORE)
    for(int i = 0; i < MAX_FLIGHTS; i++) 
    {

        pid = fork();

        if(pid == 0) 
        {
            close(pipefd[0]); // child doesn't read pipe

            char id[10], shm_str[10];

            sprintf(id, "%d", i + 1);      // flight ID
            sprintf(shm_str, "%d", shmid); // shared memory ID

            execl("./flight", "flight", id, shm_str, NULL);

            perror("exec failed (flight)");
            exit(1);
        }
    }

    // Parent (Controller)
    close(pipefd[0]);  // parent only writes to pipe

    // Create Flight Processes (SECOND BLOCK - WITH SEMAPHORE)
    for(int i = 0; i < MAX_FLIGHTS; i++) 
    {

    	pid = fork();

    	if(pid == 0) 
    	{
          close(pipefd[0]);

          char id[10], shm_str[10];

          sprintf(id, "%d", i + 1);       // flight ID
          sprintf(shm_str, "%d", shmid);  // shared memory ID

          char sem_str[10];
          sprintf(sem_str, "%d", semid);  // semaphore ID

          execl("./flight", "flight", id, shm_str, sem_str, NULL);

          perror("exec failed (flight)");
          exit(1);
        }
    }
    
    // Send initial log message
    write(pipefd[1], "System Started\n", 15);

    // Monitor Shared Memory (Flight Status Board)
    for(int t = 0; t < 10; t++) 
    {

        printf("\n--- Flight Status Board ---\n");

        for(int i = 0; i < MAX_FLIGHTS; i++) 
        {

            char logmsg[100];

            // Display flight information
            printf("Flight %d | Gate %d | Delay %d | Status: %s\n",
                   data->flights[i].flight_id,
                   data->flights[i].gate,
                   data->flights[i].delay,
                   data->flights[i].status);

            // Prepare log message
            sprintf(logmsg, "Flight %d Status: %s\n",
                    data->flights[i].flight_id,
                    data->flights[i].status);

            // Send log to logger via pipe
            write(pipefd[1], logmsg, strlen(logmsg));
        }

        sleep(2);  // wait before next update
    }

    // Close pipe write end
    close(pipefd[1]);
   

    // Wait for all child processes to finish
    while(wait(NULL) > 0);
    
    // Remove semaphore
    semctl(semid, 0, IPC_RMID);

    // Cleanup Shared Memory
    shmdt(data);                   // detach
    shmctl(shmid, IPC_RMID, NULL); // delete

    printf("Controller exiting cleanly.\n");

    return 0;
}
