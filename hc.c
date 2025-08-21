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
    
    // Ustaw gniazdo na nieblokujace
    fcntl(sock, F_SETFL, O_NONBLOCK);
    
    char buffer[4096];
    
    while (1) {
        fd_set fds;
        FD_ZERO(&fds);
        FD_SET(sock, &fds);
        FD_SET(STDIN_FILENO, &fds);
        
        select(sock + 1, &fds, NULL, NULL, NULL);

        // Czytanie z gniazda i wypisywanie na ekran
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
        
        // Czytanie z klawiatury i wysylanie do serwera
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
        fprintf(stderr, "Uzycie: %s <hostname> <port> [-m]\n", argv[0]);
        return 1;
    }

    char *hostname = argv[1];
    int port = atoi(argv[2]);
    char ip[INET_ADDRSTRLEN];
    int sock;
    struct sockaddr_in server_addr;
    int mode = -1; // -1: nierozpoznany, 0: HTTP, 1: INTERAKTYWNY
    int force_menu = 0;

    for (int i = 3; i < argc; i++) {
        if (strcmp(argv[i], "-m") == 0) {
            force_menu = 1;
        }
    }

    if (!force_menu) {
        if (port == 80 || port == 443) {
            mode = 0; // HTTP
        } else {
            mode = 1; // Tryb interaktywny dla wszystkich innych portow
        }
    }

    if (force_menu) {
        printf("\n--- MENU ---\n");
        printf("Port %d jest niestandardowy lub wymuszono menu. Wybierz protokół:\n", port);
        printf("1. Polacz i wyslij zapytanie HTTP\n");
        printf("2. Polacz i rozpocznij interaktywna sesje (TELNET/FTP)\n");
        printf("3. Wyjscie\n");
        printf("Wybierz opcje: ");
        int choice;
        scanf("%d", &choice);
        if (choice == 1) {
            mode = 0;
        } else if (choice == 2) {
            mode = 1;
        } else {
            return 0; // Wyjscie
        }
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
        printf("Wykryto tryb HTTP. Wysylanie zapytania...\n");
        handle_http_request(sock, hostname);
    } else if (mode == 1) {
        if (port == 21) {
             printf("Wykryto port 21. Sugeruje interaktywny tryb FTP.\n");
             handle_interactive_session(sock, hostname, "ftp");
        } else if (port == 23) {
             printf("Wykryto port 23. Sugeruje interaktywny tryb TELNET.\n");
             handle_interactive_session(sock, hostname, "telnet");
        } else {
             handle_interactive_session(sock, hostname, "custom");
        }
    }

    close(sock);
    return 0;
}