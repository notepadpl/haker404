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

// Funkcja do rozwiązywania nazwy hosta na adres IP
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

// Funkcja obsługująca połączenie HTTP
void handle_http_request(int sock, char *hostname) {
    FILE *fp;
    if ((fp = fopen("http_response.html", "w")) == NULL) {
        printf("Blad: nie mozna otworzyc pliku do zapisu.\n");
        return;
    }

    char request_buffer[4096];
    sprintf(request_buffer, "GET / HTTP/1.1\r\nHost: %s\r\nConnection: close\r\n\r\n", hostname);
    
    printf("\n--- Wysylanie zapytania HTTP ---\n");
    printf("%s", request_buffer);

    if (send(sock, request_buffer, strlen(request_buffer), 0) < 0) {
        perror("send");
        fclose(fp);
        return;
    }
    
    printf("--- Otrzymana odpowiedz ---\n");
    char buffer[4096];
    int bytes_received;
    while ((bytes_received = recv(sock, buffer, sizeof(buffer) - 1, 0)) > 0) {
        buffer[bytes_received] = '\0';
        printf("%s", buffer);
        fprintf(fp, "%s", buffer);
    }
    if (bytes_received < 0) {
        perror("recv");
    }
    printf("\n--- Koniec odpowiedzi ---\n");
    fclose(fp);
    printf("Odpowiedz zapisano w pliku 'http_response.html'.\n");
}

// Funkcja obsługująca połączenie Telnet
void handle_telnet_session(int sock, char *hostname) {
    FILE *fp;
    if ((fp = fopen("telnet_log.txt", "w")) == NULL) {
        printf("Blad: nie mozna otworzyc pliku do zapisu.\n");
        return;
    }
    printf("--- Rozpoczynam sesje Telnet z %s ---\n", hostname);
    printf("Wpisz 'exit' aby zakonczyc.\n");
    
    fcntl(sock, F_SETFL, O_NONBLOCK);
    
    while (1) {
        fd_set fds;
        FD_ZERO(&fds);
        FD_SET(sock, &fds);
        FD_SET(STDIN_FILENO, &fds);
        
        select(sock + 1, &fds, NULL, NULL, NULL);

        if (FD_ISSET(sock, &fds)) {
            char buffer[4096];
            int bytes_received = recv(sock, buffer, sizeof(buffer) - 1, 0);
            if (bytes_received <= 0) {
                printf("\nPolaczenie zamkniete przez serwer.\n");
                break;
            }
            buffer[bytes_received] = '\0';
            printf("%s", buffer);
            fprintf(fp, "%s", buffer);
            fflush(stdout);
        }
        
        if (FD_ISSET(STDIN_FILENO, &fds)) {
            char input_buffer[4096];
            if (fgets(input_buffer, sizeof(input_buffer), stdin) != NULL) {
                if (strncmp(input_buffer, "exit", 4) == 0) {
                    break;
                }
                send(sock, input_buffer, strlen(input_buffer), 0);
                fprintf(fp, "[Klient]: %s", input_buffer);
            }
        }
    }
    
    printf("--- Sesja Telnet zakonczona ---\n");
    fclose(fp);
    printf("Logi zapisano w pliku 'telnet_log.txt'.\n");
}

int main(int argc, char *argv[]) {
    if (argc != 3) {
        fprintf(stderr, "Uzycie: %s <hostname> <port>\n", argv[0]);
        return 1;
    }

    char *hostname = argv[1];
    int port = atoi(argv[2]);
    char ip[INET_ADDRSTRLEN];
    int sock;
    struct sockaddr_in server_addr;
    int choice;
    
    if (hostname_to_ip(hostname, ip) != 0) {
        return 1;
    }
    printf("Host: %s resolved to IP: %s\n", hostname, ip);
    
    printf("\n--- MENU ---\n");
    printf("1. Polacz i wyslij zapytanie HTTP\n");
    printf("2. Polacz i rozpocznij sesje Telnet\n");
    printf("3. Wyjscie\n");
    printf("Wybierz opcje: ");
    scanf("%d", &choice);

    if (choice < 1 || choice > 3) {
        printf("Nieprawidlowy wybor.\n");
        return 1;
    }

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

    if (choice == 1) {
        handle_http_request(sock, hostname);
    } else if (choice == 2) {
        handle_telnet_session(sock, hostname);
    }

    close(sock);
    return 0;
}