#include <arpa/inet.h>
#include <netinet/in.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>

int main(int argc, char *argv[]) {
  // получаем IP сервера, порт и размер буфера из аргументов командной строки (вместо #define)
  if (argc < 4) {
    printf("Usage: %s <server_ip> <port> <bufsize>\n", argv[0]);
    exit(1);
  }

  int port = atoi(argv[2]);
  int bufsize = atoi(argv[3]);
  if (port <= 0 || bufsize <= 0) {
    printf("Port and bufsize must be positive numbers\n");
    exit(1);
  }

  int fd;
  int nread;
  char *buf = malloc((size_t)bufsize);
  struct sockaddr_in servaddr;
  size_t addr_size = sizeof(struct sockaddr_in);

  if ((fd = socket(AF_INET, SOCK_STREAM, 0)) < 0) {
    perror("socket creating");
    free(buf);
    exit(1);
  }

  memset(&servaddr, 0, addr_size);
  servaddr.sin_family = AF_INET;

  if (inet_pton(AF_INET, argv[1], &servaddr.sin_addr) <= 0) {
    perror("bad address");
    close(fd);
    free(buf);
    exit(1);
  }

  servaddr.sin_port = htons((uint16_t)port);

  // устанавливаем TCP-соединение с сервером
  if (connect(fd, (struct sockaddr *)&servaddr, (socklen_t)addr_size) < 0) {
    perror("connect");
    close(fd);
    free(buf);
    exit(1);
  }

  write(1, "Input message to send\n", 22);
  while ((nread = read(0, buf, (size_t)bufsize)) > 0) {
    if (write(fd, buf, (size_t)nread) < 0) {
      perror("write");
      close(fd);
      free(buf);
      exit(1);
    }
  }

  close(fd);
  free(buf);
  return 0;
}
