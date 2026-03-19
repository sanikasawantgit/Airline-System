#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>
#include <fcntl.h>
#include <string.h>

int main(int argc, char *argv[]) 
{

    int fd = atoi(argv[1]);  // pipe read end (received from controller)
    char buffer[100];        // buffer to store incoming log messages

    // Open file
    int fd_file = open("flight_log.txt", O_CREAT | O_RDWR, 0666);

    if(fd_file < 0) 
    {
        perror("File open failed");
        return 1;
    }

    // Write initial header
    write(fd_file, "Total Logs: 000\n----------------\n", 35);

    int count = 0;

    printf("Logger Started (PID=%d)\n", getpid());

    while(1) 
    {

        int n = read(fd, buffer, sizeof(buffer));

        if(n <= 0)
            break;

        // Print to terminal
        printf("LOG: %s", buffer);

        // Write to file
        write(fd_file, buffer, strlen(buffer));

        count++;
    }

    // Move file pointer to beginning using lseek 
    lseek(fd_file, 0, SEEK_SET);

    char header[50];
    sprintf(header, "Total Logs: %03d\n----------------\n", count);

    write(fd_file, header, strlen(header));

    close(fd_file);

    printf("Logger exiting...\n");

    return 0;
}
