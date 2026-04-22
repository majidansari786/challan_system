#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <time.h>
#include <sys/types.h>
#include <sys/wait.h>

// Structure to store violation data
struct Violation {
    char plate[20];
    int speed;
    int limit;
};

// Function to check server key
int check_key(char key[]) {
    if (strcmp(key, "1234") == 0) {
        return 1;
    }
    return 0;
}

// Function to save challan in file
void save_challan(struct Violation v) {
    FILE *fp;
    fp = fopen("challan.txt", "a");  // append mode

    if (fp == NULL) {
        printf("Error opening file\n");
        return;
    }

    int fine = (v.speed - v.limit) * 100;

    fprintf(fp, "Plate: %s | Speed: %d | Limit: %d | Fine: %d\n",
            v.plate, v.speed, v.limit, fine);

    fclose(fp);

    printf("Challan saved for %s\n", v.plate);
}

// Camera (child process)
void camera(int write_fd) {
    char plates[3][20] = {"DL1234", "MH5678", "KA9999"};
    int limit = 60;

    for (int i = 0; i < 3; i++) {
        sleep(1);

        int speed = 50 + rand() % 40;

        if (speed > limit) {
            struct Violation v;

            strcpy(v.plate, plates[i]);
            v.speed = speed;
            v.limit = limit;

            printf("Camera: Speeding detected %s (%d)\n", v.plate, v.speed);

            write(write_fd, &v, sizeof(v));
        } else {
            printf("Camera: %s is safe (%d)\n", plates[i], speed);
        }
    }

    close(write_fd);
}

// Server (parent process)
void server(int read_fd) {
    printf("Server starting...\n");

    if (!check_key("1234")) {
        printf("Wrong key! Server stopped\n");
        exit(1);
    }

    printf("Server ready\n");

    struct Violation v;

    while (read(read_fd, &v, sizeof(v)) > 0) {
        save_challan(v);
    }

    close(read_fd);
    printf("Server stopped\n");
}

int main() {
    int fd[2];

    if (pipe(fd) == -1) {
        printf("Pipe error\n");
        return 1;
    }

    int pid = fork();

    if (pid == 0) {
        // child → camera
        close(fd[0]);
        camera(fd[1]);
    } else {
        // parent → server
        close(fd[1]);
        server(fd[0]);

        wait(NULL);
    }

    return 0;
}