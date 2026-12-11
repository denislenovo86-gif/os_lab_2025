#include <arpa/inet.h>
#include <netinet/in.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

int main(int argc, char *argv[]) {
  // порт сервера и размер буфера задаются через аргументы командной строки
  if (argc < 3) {
    printf("Usage: %s <port> <bufsize>\n", argv[0]);
    exit(1);
  }

  int serv_port = atoi(argv[1]);
  int bufsize = atoi(argv[2]);
  if (serv_port <= 0 || bufsize <= 0) {
    printf("Port and bufsize must be positive numbers\n");
    exit(1);
  }

  int sockfd, n;
  char *mesg = malloc((size_t)bufsize + 1);
  char ipadr[16];
  struct sockaddr_in servaddr;
  struct sockaddr_in cliaddr;
  socklen_t slen = sizeof(struct sockaddr_in);

  if ((sockfd = socket(AF_INET, SOCK_DGRAM, 0)) < 0) {
    perror("socket problem");
    free(mesg);
    exit(1);
  }

  memset(&servaddr, 0, slen);
  servaddr.sin_family = AF_INET;
  servaddr.sin_addr.s_addr = htonl(INADDR_ANY);
  servaddr.sin_port = htons((uint16_t)serv_port);

  if (bind(sockfd, (struct sockaddr *)&servaddr, slen) < 0) {
    perror("bind problem");
    close(sockfd);
    free(mesg);
    exit(1);
  }
  printf("SERVER starts on port %d...\n", serv_port);

  // принимаем датаграмму от клиента и отправляем её обратно (эхо-ответ)
  while (1) {
    socklen_t len = slen;

    if ((n = recvfrom(sockfd, mesg, (size_t)bufsize, 0, (struct sockaddr *)&cliaddr, &len)) < 0) {
      perror("recvfrom");
      close(sockfd);
      free(mesg);
      exit(1);
    }
    mesg[n] = '\0';

    printf("REQUEST %s      FROM %s : %d\n", mesg,
           inet_ntop(AF_INET, (void *)&cliaddr.sin_addr.s_addr, ipadr, 16),
           ntohs(cliaddr.sin_port));

    if (sendto(sockfd, mesg, (size_t)n, 0, (struct sockaddr *)&cliaddr, len) < 0) {
      perror("sendto");
      close(sockfd);
      free(mesg);
      exit(1);
    }
  }
}
