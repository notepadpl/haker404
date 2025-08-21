#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <unistd.h>

int main(int argc, char *argv[]) {
    // Sprawdzenie argumentów. Oczekiwane: <hostname> <port>
    if (argc != 3) {
        fprintf(stderr, "Użycie: %s <hostname> <port>\n", argv[0]);
        return 1;
    }

    char *hostname = argv[1];
    int port = atoi(argv[2]); // Konwersja argumentu na liczbę całkowitą
    char ip[INET_ADDRSTRLEN];
    int sock;
    struct sockaddr_in server_addr;
    struct hostent *he;

    // 1. Rozwiązanie nazwy hosta na adres IP
    if ((he = gethostbyname(hostname)) == NULL) {
        herror("gethostbyname");
        return 1;
    }
    struct in_addr **addr_list = (struct in_addr **)he->h_addr_list;
    strcpy(ip, inet_ntoa(*addr_list[0]));
    printf("Host: %s resolved to IP: %s\n", hostname, ip);

    // 2. Tworzenie gniazda (socket)
    sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock < 0) {
        perror("socket");
        return 1;
    }

    // 3. Konfiguracja adresu serwera z podanym portem
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(port); // Użycie portu podanego przez użytkownika
    inet_pton(AF_INET, ip, &server_addr.sin_addr);

    // 4. Nawiązanie połączenia z serwerem
    if (connect(sock, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        perror("connect");
        close(sock);
        return 1;
    }
    printf("Connected to server on port %d.\n", port);

    // 5. Ręczne budowanie zapytania HTTP
    char request[1024];
    sprintf(request, "GET / HTTP/1.1\r\nHost: %s\r\nConnection: close\r\n\r\n", hostname);
    
    // 6. Wysyłanie zapytania
    if (send(sock, request, strlen(request), 0) < 0) {
        perror("send");
        close(sock);
        return 1;
    }
    printf("Request sent:\n%s\n", request);

    // 7. Odbieranie i wyświetlanie odpowiedzi
    char buffer[4096];
    int bytes_received;
    while ((bytes_received = recv(sock, buffer, sizeof(buffer) - 1, 0)) > 0) {
        buffer[bytes_received] = '\0';
        printf("%s", buffer);
    }

    if (bytes_received < 0) {
        perror("recv");
    }

    // 8. Zamykanie połączenia
    close(sock);

    return 0;
}