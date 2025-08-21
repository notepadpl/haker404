#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <unistd.h>
#include <fcntl.h>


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

// Funkcja do obsługi GET
void handle_http_get(int sock, char *hostname) {
    FILE *fp;
    if ((fp = fopen("get_response.html", "w")) == NULL) {
        printf("Blad: nie mozna otworzyc pliku do zapisu.\n");
        return;
    }
    char request_buffer[4096];
    sprintf(request_buffer, "GET / HTTP/1.1\r\nHost: %s\r\nConnection: close\r\n\r\n", hostname);
    printf("\n--- Wysylanie zapytania GET ---\n");
    printf("%s", request_buffer);
    if (send(sock, request_buffer, strlen(request_buffer), 0) < 0) {
        perror("send");
        fclose(fp);
        return;
    }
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
    printf("\n--- Koniec odpowiedzi GET ---\n");
    fclose(fp);
}

// Funkcja do obsługi HEAD (przechwytywanie ciasteczek)
void handle_http_head(int sock, char *hostname) {
    printf("\n--- Rozpoczynam przechwytywanie ciasteczek (HEAD) ---\n");
    char request_buffer[4096];
    sprintf(request_buffer, "HEAD / HTTP/1.1\r\nHost: %s\r\nConnection: close\r\n\r\n", hostname);
    
    printf("Wysylanie: %s", request_buffer);
    if (send(sock, request_buffer, strlen(request_buffer), 0) < 0) {
        perror("send");
        return;
    }
    
    printf("--- Otrzymane naglowki ---\n");
    char buffer[4096];
    int bytes_received;
    
    while ((bytes_received = recv(sock, buffer, sizeof(buffer) - 1, 0)) > 0) {
        buffer[bytes_received] = '\0';
        // Tutaj można dodać logikę parsowania nagłówków
        printf("%s", buffer);
        
        // Proste wyszukiwanie nagłówka Set-Cookie
        char *cookie_header = strstr(buffer, "Set-Cookie:");
        if (cookie_header != NULL) {
            printf("\n\n!!! ZNALEZIONO CIASTECZKO !!!\n");
            printf("%s\n\n", cookie_header);
        }
    }
    if (bytes_received < 0) {
        perror("recv");
    }
    printf("--- Koniec odpowiedzi HEAD ---\n");
}


// Funkcja do obsługi interaktywnych połączeń (Telnet/FTP)
void handle_interactive_session(int sock, char *hostname, char *protocol_name) {
    FILE *fp;
    char log_filename[256];
    sprintf(log_filename, "%s_log.txt", protocol_name);
    if ((fp = fopen(log_filename, "w")) == NULL) {
        printf("Blad: nie mozna otworzyc pliku do zapisu.\n");
        return;
    }
    printf("--- Rozpoczynam interaktywna sesje (%s) z %s ---\n", protocol_name, hostname);
    printf("Wpisz 'exit' aby zakonczyc. Wysylane dane sa automatycznie logowane.\n");
    fcntl(sock, F_SETFL, O_NONBLOCK);
    char buffer[4096];
    while (1) {
        fd_set fds;
        FD_ZERO(&fds);
        FD_SET(sock, &fds);
        FD_SET(STDIN_FILENO, &fds);
        select(sock + 1, &fds, NULL, NULL, NULL);
        if (FD_ISSET(sock, &fds)) {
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
                if (strncmp(input_buffer, "exit\n", 5) == 0) {
                    break;
                }
                send(sock, input_buffer, strlen(input_buffer), 0);
                fprintf(fp, "[Klient]: %s", input_buffer);
            }
        }
    }
    printf("--- Sesja interaktywna (%s) zakonczona ---\n", protocol_name);
    fclose(fp);
    printf("Logi zapisano w pliku '%s'.\n", log_filename);
}

int main(int argc, char *argv[]) {
    if (argc < 3) {
        fprintf(stderr, "Uzycie: %s <hostname> <port>\n", argv[0]);
        return 1;
    }
    char *hostname = argv[1];
    int port = atoi(argv[2]);
    char ip[INET_ADDRSTRLEN];
    int sock;
    struct sockaddr_in server_addr;
    int mode = -1;
    
    // --- Nowe menu, bardziej dynamiczne ---
    printf("\n--- MENU ---\n");
    printf("Wybierz tryb operacji dla hosta %s na porcie %d:\n", hostname, port);
    printf("1. Standardowy HTTP GET\n");
    printf("2. Przechwytywanie ciasteczek HTTP HEAD\n");
    printf("3. Sesja interaktywna (Telnet/FTP)\n");
    printf("4. Wyjscie\n");
    printf("Wybierz opcje: ");
    int choice;
    scanf("%d", &choice);
    if (choice == 1) {
        mode = 0; // GET
    } else if (choice == 2) {
        mode = 1; // HEAD
    } else if (choice == 3) {
        mode = 2; // Interactive
    } else {
        return 0;
    }
    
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

    if (mode == 0) {
        handle_http_get(sock, hostname);
    } else if (mode == 1) {
        handle_http_head(sock, hostname);
    } else if (mode == 2) {
        if (port == 21) {
            handle_interactive_session(sock, hostname, "ftp");
        } else if (port == 23) {
            handle_interactive_session(sock, hostname, "telnet");
        } else {
            handle_interactive_session(sock, hostname, "custom");
        }
    }
    close(sock);
    return 0;
}