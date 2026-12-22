#include <errno.h>
#include <netinet/in.h>
#include <netinet/ip.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/event.h>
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
  int kq = kqueue();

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
  while (1) {
    ssize_t bytes_read = recv(client_fd, buffer, sizeof(buffer), 0);
    // if (bytes_read <= 0)
    //  break;
    // send(client_fd, response, strlen(response), 0);
    if (kq <= 0)
      break;
  }

  // If you are doing an event loop, look into the epoll() syscall if you're on
  // linux, and the kqueue() syscall if you're on Mac (Just open their man
  // pages)

  // The best explanation for event loop I've seen is this talk by Philip Robert
  // (https://www.youtube.com/watch?v=8aGhZQkoFbQ&ab_channel=JSConf) — What the
  // heck is the event loop anyway?

  // Redis Event Loop Implementation:
  // Redis uses ONE MAIN THREAD running an infinite while loop (aeMain) to
  // handle thousands of clients and scheduled tasks sequentially without
  // blocking. Redis tracks only two types of work inside it's loop:
  // a.  File Events: Network activity on sockets. When a client connect, sends
  // a command, or is ready to recieve a reply, the operating system treats that
  // socket like a file and flags it as "ready".
  // b. Time Events: Scheduled background alarms. The main timer is serverCron
  // (running every 100ms by default), which cleans up expired keys, updates
  // stats, and checks replication.

  // How One Loop Iteration Works (aeProcessEvents)
  // Every single tick of the aeMain loop follows the exact same 5-step cycle:
  // 1. Calculate sleep time. Redis checks its list of Time Events to find the
  // soonest upcoming alarm. If the next alarm goes off in 40ms, Redis tells
  // itself: "Don't sleep longer than 40ms."
  // 2. Run beforeSleep tasks. Right before resting, Redis does quick
  // housekeeping—such as flushing disk logs (AOF) and queuing up replies for
  // clients.
  // 3. Sleep and wait (aeApiPoll). Redis hands all active client sockets to the
  // operating system's I/O multiplexer (epoll on Linux, kqueue on macOS) and
  // goes to sleep. The OS watches thousands of idle connections at near-zero
  // CPU cost and wakes Redis up the instant any socket has data ready—or when
  // the 40ms timer runs out.
  // 4. Process File Events. For every socket the OS woke it up for, Redis runs
  // its matching callback:
  // • New connection? Run acceptTcpHandler.
  // • Incoming command? Run readQueryFromClient, execute the command in memory,
  // and queue the answer.
  // • Client ready for data? Run sendReplyToClient.
  // 5. Process Time Events. Redis checks its timer list and runs any alarm
  // whose deadline has passed (like serverCron). Then the loop immediately
  // repeats from Step 1.

  // Why This Design Works
  // Because every command executes one by one on a single thread inside Step 4,
  // Redis never needs complex locks or thread synchronization—commands are
  // naturally atomic. As long as no single command takes a long time to run
  // (like scanning millions of keys at once), the loop spins thousands of times
  // per second with sub-millisecond latency. For further reading on the C
  // structs (aeEventLoop, aeFileEvent) and hooks, see the Redis Event Library
  // Documentation.

  close(client_fd);
  close(server_fd);

  return 0;
}
