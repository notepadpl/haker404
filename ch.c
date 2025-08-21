
#include <stdio.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <string.h>
#include <arpa/inet.h>
#include <termios.h>
#include <termios.h>
#include <fcntl.h>
 
#include<stdio.h>                // printf
#include<string.h>                // strlen
              // string
#include<sys/socket.h>            // socket
#include<arpa/inet.h>            // inet_addr
#include<netdb.h>                // hostenta
#include <unistd.h>

#include<sys/socket.h>            // socket
#include<arpa/inet.h>     


/*telnet*/
#define IAC 255
#define CMD 0xff
#define DONT 0xfe
#define DO 0xfd
#define WONT 0xfc
#define WILL 0xfb
#define SB 0xfa
#define GA 0xf9
#define EL 0xf8
#define EC 0xf7
#define AYT 0xf6
#define AO 0xf5
#define IP 0xf4
#define BREAK 0xf3
#define SYNCH 0xf2
#define NOP 0xf1
#define SE 0xf0
#define EOR     0xef
#define ABORT 0xee
#define SUSP 0xed
#define xEOF 0xec
/*ftp*/
#define PRELIM 1
#define COMPLETE 2
#define CONTINUE 3
#define TRANSIENT 4
#define ERROR 5
#define RRQ 01
#define WRQ 02
#define DATA 03
#define ACK 04
#define REC_ESC '\377'
#define REC_EOR '\001'
#define REC_EOF '\002'
#define BLK_EOR 0x80
#define BLK_EOF 0x40
#define BLK_ERRORS 0x20
#define BLK_RESTART 0x10

#define BUFLEN 20
int len;

 unsigned char buf[BUFLEN + 1];

static struct termios tin;

 struct timeval ts;
  
    ssize_t numBytesRecv = 10;
      char replyMessage[520];
         char *replyMessage2[5200];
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
      int nread; /* return from read() */
 int nready;
 int maxfd;
    if ((fp = fopen("telnet_log.txt", "w")) == NULL) {
        printf("Blad: nie mozna otworzyc pliku do zapisu.\n");
        return;
    }
    printf("--- Rozpoczynam sesje Telnet z %s ---\n", hostname);
    printf("Wpisz 'exit' aby zakonczyc.\n");
    fcntl(sock, F_SETFL, O_NONBLOCK);
while(1){
           fd_set fds;
  /* Set up polling. */
 FD_ZERO(&fds);
        if (sock != 0)
            FD_SET(sock, &fds);
        FD_SET(0, &fds);

        // wait for data
        int nready = select(sock + 1, &fds, (fd_set *) 0, (fd_set *) 0, &ts);
        if (nready < 0) {
            perror("select. Error");
            return 1;
        }
        else if (nready == 0) {
            ts.tv_sec = 1; // 1 second
            ts.tv_usec = 0;
        }
        else if (sock != 0 && FD_ISSET(sock, &fds)) {
            // start by reading a single byte
            int rv;
            if ((rv = recv(sock , buf , 1 , 0)) < 0){
     
                return 1;}
            else if (rv == 0) {
       
                printf("Connection closed by the remote end\n\r");
                return 0;
            }

            if (buf[0] == CMD) {
                // read 2 more bytes
                len = recv(sock , buf + 1 , 2 , 0);
           
                if (len  < 0){
   
                    return 1;}
                else if (len == 0) {
         
                    printf("Connection closed by the remote end\n\r");
                    return 0;
                }
                //negotiate(sock, buf, 3);
            }
            else {
                len = 1;
                buf[len] = '\0';
                printf("%s", buf);
                   fprintf(fp,"%s", buf);
                fflush(0);
           //     tcflush(sock, 0);
     
            }
        }
       
        else if (FD_ISSET(0, &fds)) {
            buf[0] = getc(stdin); //fgets(buf, 1, stdin);
            if (send(sock, buf, 1, 0) < 0)
                return 1;
            if (buf[0] == '\n') // with the terminal in raw mode we need to force a LF
                putchar('\r');
        }
   
 }
    
     
    printf("--- Sesja Telnet zakonczona ---\n");
    fclose(fp);
    printf("Logi zapisano w pliku 'telnet_log.txt'.\n");
}

// NOWA FUNKCJA DO OBSŁUGI FTP
void handle_ftp_session(int sock, char *hostname) {
    FILE *fp;
    if ((fp = fopen("ftp_log.txt", "w")) == NULL) {
        printf("Blad: nie mozna otworzyc pliku do zapisu.\n");
        return;
    }
    printf("--- Rozpoczynam sesje FTP z %s ---\n", hostname);
    char buffer[4096];
    int bytes_received;

    // Odbieranie powitania od serwera
    if ((bytes_received = recv(sock, buffer, sizeof(buffer) - 1, 0)) > 0) {
        buffer[bytes_received] = '\0';
        printf("%s", buffer);
        fprintf(fp, "%s", buffer);
    } else {
        perror("recv");
        fclose(fp);
        return;
    }

    // Wysłanie komendy USER anonymous
    char user_cmd[] = "USER anonymous\r\n";
    printf("Wysylanie: %s", user_cmd);
    fprintf(fp, "[Klient]: %s", user_cmd);
    send(sock, user_cmd, strlen(user_cmd), 0);
    
    if ((bytes_received = recv(sock, buffer, sizeof(buffer) - 1, 0)) > 0) {
        buffer[bytes_received] = '\0';
        printf("%s", buffer);
        fprintf(fp, "%s", buffer);
    } else {
        perror("recv");
        fclose(fp);
        return;
    }

    // Wysłanie komendy PASS (haslo jest dowolnym tekstem)
    char pass_cmd[] = "PASS test@example.com\r\n";
    printf("Wysylanie: %s", pass_cmd);
    fprintf(fp, "[Klient]: %s", pass_cmd);
    send(sock, pass_cmd, strlen(pass_cmd), 0);
    
    if ((bytes_received = recv(sock, buffer, sizeof(buffer) - 1, 0)) > 0) {
        buffer[bytes_received] = '\0';
        printf("%s", buffer);
        fprintf(fp, "%s", buffer);
    } else {
        perror("recv");
        fclose(fp);
        return;
    }
    
    printf("--- Pomyślnie zalogowano, sesja FTP zakonczona ---\n");
    fclose(fp);
    printf("Logi zapisano w pliku 'ftp_log.txt'.\n");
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
    int mode = -1;
    int force_menu = 0;

    for (int i = 3; i < argc; i++) {
        if (strcmp(argv[i], "-m") == 0) {
            force_menu = 1;
        }
    }

    if (!force_menu) {
        if (port == 80 || port == 443) {
            mode = 0; // HTTP
        } else if (port) {
            mode = 1; // Telnet
        } else if (port == 21) {
            mode = 2; // FTP
        }
    }

    if (mode == -1 || force_menu) {
        printf("\n--- MENU ---\n");
        printf("Port %d jest niestandardowy lub wymuszono menu. Wybierz protokół:\n", port);
        printf("1. Polacz i wyslij zapytanie HTTP\n");
        printf("2. Polacz i rozpocznij sesje Telnet\n");
        printf("3. Polacz i zautomatyzuj logowanie FTP\n");
        printf("4. Wyjscie\n");
        printf("Wybierz opcje: ");
        int choice;
        scanf("%d", &choice);
        if (choice == 1) {
            mode = 0;
        } else if (choice == 2) {
            mode = 1;
        } else if (choice == 3) {
            mode = 2;
        } else {
            return 0;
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
        printf("Wykryto tryb Telnet. Rozpoczynam sesje...\n");
        handle_telnet_session(sock, hostname);
    } else if (mode == 2) {
        printf("Wykryto tryb FTP. Automatyzacja logowania...\n");
        handle_ftp_session(sock, hostname);
    }

    close(sock);
    return 0;
}