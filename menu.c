#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <unistd.h>
#include <fcntl.h>

// Funkcja do wyświetlania pomocy
void show_help(char *program_name) {
    printf("Uzycie: %s <hostname> <port>\n", program_name);
    printf("Opcje:\n");
    printf("  -h, --help    Wyswietla te informacje pomocy.\n");
    printf("\n");
    printf("Program laczy sie z podanym hostem i portem, po czym\n");
    printf("otwiera interaktywna sesje, logujac dane do pliku.\n");
    printf("Wpisz 'exit' aby zakonczyc sesje.\n");
}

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
        // Uzycie snprintf dla bezpieczenstwa
        snprintf(ip, INET_ADDRSTRLEN, "%s", inet_ntoa(*addr_list[0]));
        return 0;
    }
    return 1;
}

// Funkcja do obslugi interaktywnej sesji
void handle_interactive_session(int sock, char *hostname, int port) {
    FILE *fp;
    char log_filename[256];
    
    snprintf(log_filename, sizeof(log_filename), "session_%s_%d.log", hostname, port);

    if ((fp = fopen(log_filename, "w")) == NULL) {
        printf("Blad: nie mozna otworzyc pliku logu.\n");
        return;
    }

    printf("--- Rozpoczynam interaktywna sesje z %s:%d ---\n", hostname, port);
    printf("Wpisz 'exit' aby zakonczyc. Logi zapisane w pliku '%s'.\n", log_filename);

    // Ustaw gniazdo na tryb nieblokujący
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
            fprintf(fp, "[Serwer]: %s", buffer);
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
    printf("--- Sesja interaktywna zakonczona ---\n");
    fclose(fp);
}

int main(int argc, char *argv[]) {
    // Sprawdzanie argumentow wiersza polecen
    if (argc < 3 || strcmp(argv[1], "-h") == 0 || strcmp(argv[1], "--help") == 0) {
        show_help(argv[0]);
        return 0;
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

    handle_interactive_session(sock, hostname, port);

    close(sock);
    return 0;
}