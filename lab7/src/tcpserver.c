#include <netinet/in.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>

int main(int argc, char *argv[]) {
  // считываем порт и размер буфера из аргументов командной строки вместо констант #define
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

  const size_t kSize = sizeof(struct sockaddr_in);

  int lfd, cfd;
  int nread;
  char *buf = malloc((size_t)bufsize);
  struct sockaddr_in servaddr;
  struct sockaddr_in cliaddr;

  if ((lfd = socket(AF_INET, SOCK_STREAM, 0)) < 0) {
    perror("socket");
    free(buf);
    exit(1);
  }

  int reuse = 1;
  setsockopt(lfd, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse));

  memset(&servaddr, 0, kSize);
  servaddr.sin_family = AF_INET;
  servaddr.sin_addr.s_addr = htonl(INADDR_ANY);
  servaddr.sin_port = htons((uint16_t)serv_port);

  if (bind(lfd, (struct sockaddr *)&servaddr, (socklen_t)kSize) < 0) {
    perror("bind");
    free(buf);
    exit(1);
  }

  if (listen(lfd, 5) < 0) {
    perror("listen");
    free(buf);
    exit(1);
  }

  printf("TCP server started on port %d\n", serv_port);

  while (1) {
    socklen_t clilen = (socklen_t)kSize;

    if ((cfd = accept(lfd, (struct sockaddr *)&cliaddr, &clilen)) < 0) {
      perror("accept");
      free(buf);
      exit(1);
    }
    printf("connection established\n");

    while ((nread = read(cfd, buf, (size_t)bufsize)) > 0) {
      write(1, buf, (size_t)nread);
    }

    if (nread == -1) {
      perror("read");
      close(cfd);
      free(buf);
      exit(1);
    }
    close(cfd);
  }
}
