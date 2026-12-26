#include <errno.h>
#include <netinet/in.h>
#include <netinet/ip.h>
#include <poll.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <sys/types.h>
#include <unistd.h>

int main() {
  // Disable output buffering
  setbuf(stdout, NULL);
  setbuf(stderr, NULL);

  // You can use print statements as follows for debugging, they'll be visible
  // when running tests.
  printf("Logs from your program will appear here!\n");

  int server_fd, client_addr_len;
  struct sockaddr_in client_addr;

  server_fd = socket(AF_INET, SOCK_STREAM, 0);
  if (server_fd == -1) {
    printf("Socket creation failed: %s...\n", strerror(errno));
    return 1;
  }

  // Since the tester restarts your program quite often, setting SO_REUSEADDR
  // ensures that we don't run into 'Address already in use' errors
  int reuse = 1;
  if (setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse)) <
      0) {
    printf("SO_REUSEADDR failed: %s \n", strerror(errno));
    return 1;
  }

  struct sockaddr_in serv_addr = {
      .sin_family = AF_INET,
      .sin_port = htons(6379),
      .sin_addr = {htonl(INADDR_ANY)},
  };

  if (bind(server_fd, (struct sockaddr *)&serv_addr, sizeof(serv_addr)) != 0) {
    printf("Bind failed: %s \n", strerror(errno));
    return 1;
  }

  int connection_backlog = 5;
  if (listen(server_fd, connection_backlog) != 0) {
    printf("Listen failed: %s \n", strerror(errno));
    return 1;
  }

  printf("Waiting for a client to connect...\n");
  client_addr_len = sizeof(client_addr);

  int client_fd =
      accept(server_fd, (struct sockaddr *)&client_addr, &client_addr_len);
  if (client_fd == -1) {
    printf("Accept failed: %s \n", strerror(errno));
    close(client_fd);
    return 1;
  }
  printf("Client connected\n");

  char buffer[1024];
  const char *response = "+PONG\r\n";
  int poll(struct pollfd * fds, nfds_t nfds, int timeout);

  struct pollfd {
    int fd;
    short events;  // request: want to read, write or both?
    short revents; // returned: can read? can write?
  };

  while (1) {
    ssize_t bytes_read = recv(client_fd, buffer, sizeof(buffer), 0);
    if (bytes_read <= 0)
      break;
    send(client_fd, response, strlen(response), 0);
  }

  // The best explanation for event loop I've seen is this talk by Philip Robert
  // (https://www.youtube.com/watch?v=8aGhZQkoFbQ&ab_channel=JSConf) — What the
  // heck is the event loop anyway?

  // 5.1 Thread-based concurrency
  // Multi-threading Psuedo Code:
  // fd = socket()
  // bind(fd, address)
  // listen(fd)
  // while True:
  //     conn_fd = accept()
  //     new_thread(do_something_with, conn_fd)
  //     # continue to accept the next client without blocking
  // def do_something_with(conn_fd):
  //     while not_quiting(conn_fd):
  //         req = read_request(conn_fd)      # blocks thread
  //         res = process(req)
  //         write_response(conn_fd, res)     # blocks thread
  //    close(conn_fd)
  close(client_fd);
  close(server_fd);

  return 0;
}
