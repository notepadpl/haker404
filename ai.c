#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <unistd.h>
#include <termios.h>
#include <fcntl.h>

// Function to resolve a hostname to an IP address
int hostname_to_ip(char *hostname, char *ip) {
    struct hostent *he;
    struct in_addr **addr_list;
    if ((he = gethostbyname(hostname)) == NULL) {
        herror("gethostbyname");
        return 1;
    }
    addr_list = (struct in_addr **)he->h_addr_list;
    if (addr_list[0] != NULL) {
        strcpy(ip, inet_ntoa(*addr_list[0]));
        return 0;
    }
    return 1;
}

// Function to handle interactive sessions (Telnet, FTP, etc.)
void handle_interactive_session(int sock, char *hostname, char *protocol_name) {
    FILE *fp;
    char log_filename[256];
    sprintf(log_filename, "%s_log.txt", protocol_name);

    if ((fp = fopen(log_filename, "w")) == NULL) {
        printf("Error: Cannot open log file.\n");
        return;
    }

    printf("--- Starting interactive session (%s) with %s ---\n", protocol_name, hostname);
    printf("Type 'exit' to end the session.\n");

    // Set socket to non-blocking mode
    fcntl(sock, F_SETFL, O_NONBLOCK);

    char buffer[4096];
    
    while (1) {
        fd_set fds;
        FD_ZERO(&fds);
        FD_SET(sock, &fds);
        FD_SET(STDIN_FILENO, &fds);
        
        select(sock + 1, &fds, NULL, NULL, NULL);

        // Check if there is data to read from the socket
        if (FD_ISSET(sock, &fds)) {
            int bytes_received = recv(sock, buffer, sizeof(buffer) - 1, 0);
            if (bytes_received <= 0) {
                printf("\nConnection closed by the remote end.\n");
                break;
            }
            buffer[bytes_received] = '\0';
            printf("%s", buffer);
            fprintf(fp, "%s", buffer);
            fflush(stdout);
        }
        
        // Check if there is data to read from the keyboard
        if (FD_ISSET(STDIN_FILENO, &fds)) {
            char input_buffer[4096];
            if (fgets(input_buffer, sizeof(input_buffer), stdin) != NULL) {
                if (strncmp(input_buffer, "exit\n", 5) == 0) {
                    break;
                }
                send(sock, input_buffer, strlen(input_buffer), 0);
                fprintf(fp, "[Client]: %s", input_buffer);
            }
        }
    }
    
    printf("--- Interactive session (%s) ended ---\n", protocol_name);
    fclose(fp);
    printf("Logs saved to '%s'.\n", log_filename);
}

int main(int argc, char *argv[]) {
    if (argc < 3) {
        fprintf(stderr, "Usage: %s <hostname> <port>\n", argv[0]);
        return 1;
    }

    char *hostname = argv[1];
    int port = atoi(argv[2]);
    char ip[INET_ADDRSTRLEN];
    int sock;
    struct sockaddr_in server_addr;

    if (hostname_to_ip(hostname, ip) != 0) {
        return 1;
    }
    printf("Host: %s resolved to IP: %s\n", hostname, ip);

    sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock < 0) {
        perror("socket");
        return 1;
    }
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(port);
    inet_pton(AF_INET, ip, &server_addr.sin_addr);

    if (connect(sock, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        perror("connect");
        close(sock);
        return 1;
    }

    // This is the core change: use a single, universal interactive session handler
    if (port == 21) {
        printf("Detected port 21. Suggesting interactive FTP mode.\n");
        handle_interactive_session(sock, hostname, "ftp");
    } else if (port == 23) {
        printf("Detected port 23. Suggesting interactive TELNET mode.\n");
        handle_interactive_session(sock, hostname, "telnet");
    } else {
        printf("Starting generic interactive session on port %d.\n", port);
        handle_interactive_session(sock, hostname, "custom");
    }

    close(sock);
    return 0;
}