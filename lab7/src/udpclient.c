#include <arpa/inet.h>
#include <netinet/in.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

int main(int argc, char **argv) {
  // передаем IP-адрес сервера, порт и размер буфера через аргументы командной строки
  if (argc < 4) {
    printf("Usage: %s <server_ip> <port> <bufsize>\n", argv[0]);
    exit(1);
  }

  int serv_port = atoi(argv[2]);
  int bufsize = atoi(argv[3]);
  if (serv_port <= 0 || bufsize <= 0) {
    printf("Port and bufsize must be positive numbers\n");
    exit(1);
  }

  int sockfd, n;
  char *sendline = malloc((size_t)bufsize);
  char *recvline = malloc((size_t)bufsize + 1);
  struct sockaddr_in servaddr;
  socklen_t slen = sizeof(struct sockaddr_in);

  memset(&servaddr, 0, sizeof(servaddr));
  servaddr.sin_family = AF_INET;
  servaddr.sin_port = htons((uint16_t)serv_port);

  if (inet_pton(AF_INET, argv[1], &servaddr.sin_addr) <= 0) {
    perror("inet_pton problem");
    free(sendline);
    free(recvline);
    exit(1);
  }

  if ((sockfd = socket(AF_INET, SOCK_DGRAM, 0)) < 0) {
    perror("socket problem");
    free(sendline);
    free(recvline);
    exit(1);
  }

  write(1, "Enter string\n", 13);

  // отправляем UDP-датаграмму серверу и ждем ответ
  while ((n = read(0, sendline, (size_t)bufsize)) > 0) {
    if (sendto(sockfd, sendline, (size_t)n, 0, (struct sockaddr *)&servaddr, slen) == -1) {
      perror("sendto problem");
      close(sockfd);
      free(sendline);
      free(recvline);
      exit(1);
    }

    int got = recvfrom(sockfd, recvline, (size_t)bufsize, 0, NULL, NULL);
    if (got == -1) {
      perror("recvfrom problem");
      close(sockfd);
      free(sendline);
      free(recvline);
      exit(1);
    }
    recvline[got] = '\0';

    printf("REPLY FROM SERVER= %s\n", recvline);
  }

  close(sockfd);
  free(sendline);
  free(recvline);
  return 0;
}
