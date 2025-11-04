#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <time.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <signal.h>

#define PORT 6767

int main() {
    int server_fd, client_fd;
    struct sockaddr_in server_addr, client_addr;
    socklen_t client_len;
    char buffer[128];
    time_t now;
    pid_t pid;

    // Ignore SIGCHLD to prevent zombie processes
    signal(SIGCHLD, SIG_IGN);

    // Create socket
    // AF_INET: IPv4, SOCK_STREAM: TCP
    server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd < 0) {
        perror("socket failed");
        exit(1);
    }

    // Setup address
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    // htons -> converts port number to network byte order.
    server_addr.sin_port = htons(PORT);

    // Bind
    if (bind(server_fd, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        perror("bind failed");
        close(server_fd);
        exit(1);
    }

    // Listen for connections
    if (listen(server_fd, 5) < 0) {
        perror("listen failed");
        close(server_fd);
        exit(1);
    }

    printf("\nDateTimeServer is running on port %d...\n", PORT);

    // Accept loop
    while (1) {
        client_len = sizeof(client_addr);
        client_fd = accept(server_fd, (struct sockaddr *)&client_addr, &client_len);
        if (client_fd < 0) {
            perror("accept failed");
            continue;
        }

        printf("New client connected (PID %d)\n", getpid());

        // Fork new process for each client
        pid = fork();

        if (pid < 0) {
            perror("fork failed");
            close(client_fd);
            continue;
        }
        else if (pid == 0) {
            // Child process 
            close(server_fd); // child doesn’t need the listening socket
            while (1) {
                now = time(NULL);
                snprintf(buffer, sizeof(buffer), "%s", ctime(&now));
                send(client_fd, buffer, strlen(buffer), 0);
                sleep(1); // send every 1 second
            }
            close(client_fd);
            exit(0);
        }
        else {
            // Parent process
            close(client_fd); // parent doesn't handle the connection
        }
    }

    close(server_fd);
    return 0;
}
