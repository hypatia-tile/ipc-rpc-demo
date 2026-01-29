/*
 * server.c - RPC server using TLV-based framing and protocol
 *
 * This server listens on a Unix domain socket and processes RPC requests.
 * Each request is received as a TLV-framed message, decoded using the
 * protocol layer, processed, and a response is sent back.
 *
 * Architecture:
 * 1. TLV Framing Layer (framing.h) - Reliable message boundaries
 * 2. RPC Protocol Layer (protocol.h) - Request/Response encoding
 * 3. Application Layer (this file) - Business logic
 */

#define _POSIX_C_SOURCE 200809L
#include "framing.h"
#include "protocol.h"

#include <stdio.h>      // printf(), fprintf(), perror()
#include <stdlib.h>     // exit()
#include <string.h>     // memset(), strncpy()
#include <sys/socket.h> // socket(), bind(), listen(), accept()
#include <sys/un.h>     // struct sockaddr_un, AF_UNIX
#include <unistd.h>     // unlink(), close()

/*
 * die - Print error message and terminate program
 *
 * Helper function for fatal errors. Uses perror() to print
 * system error details based on errno.
 */
static void die(const char *msg) {
  perror(msg);
  exit(1);
}

/*
 * main - RPC server entry point
 *
 * Creates a Unix domain socket server that processes TLV-framed RPC requests.
 * Each connection is handled sequentially in a simple accept loop.
 */
int main(void) {
  const char *path = "./rpc.sock";

  // Remove old socket file if it exists
  unlink(path);

  // Create Unix domain socket
  int s = socket(AF_UNIX, SOCK_STREAM, 0);
  if (s < 0)
    die("socket");

  // Configure socket address
  struct sockaddr_un addr;
  memset(&addr, 0, sizeof(addr));
  addr.sun_family = AF_UNIX;
  strncpy(addr.sun_path, path, sizeof(addr.sun_path) - 1);

  // Bind socket to filesystem path
  if (bind(s, (struct sockaddr *)&addr, sizeof(addr)) < 0)
    die("bind");

  // Listen for incoming connections (backlog = 16)
  if (listen(s, 16) < 0)
    die("listen");

  printf("server: listening on %s\n", path);
  fflush(stdout);

  /*
   * Main accept loop - Sequential request processing
   *
   * For each connection:
   * 1. Accept connection
   * 2. Receive TLV-framed request
   * 3. Decode RPC request
   * 4. Execute operation
   * 5. Encode RPC response
   * 6. Send TLV-framed response
   * 7. Close connection
   */
  for (;;) {
    // Accept new connection
    int c = accept(s, NULL, NULL);
    if (c < 0)
      die("accept");

    // Receive TLV-framed message from client
    uint8_t *msg = NULL;
    uint32_t len = 0;

    int r = recv_frame(c, &msg, &len);
    if (r <= 0) {
      // EOF or error receiving frame
      close(c);
      free(msg);
      continue;
    }

    Request req;
    Response res;

    // Decode and process the RPC request
    if (!decode_request(msg, len, &req)) {
      // Malformed request
      res.status = ST_ERR;
      res.result = 0;
    } else if (req.opcode == OP_ADD) {
      // Handle ADD operation (opcode acts as TLV "Type" field)
      res.status = ST_OK;
      res.result = req.a + req.b;
    } else {
      // Unknown opcode
      res.status = ST_ERR;
      res.result = 0;
    }

    free(msg);

    // Encode the response to binary TLV format
    uint8_t out[16];
    uint32_t out_len = 0;
    if (!encode_response(&res, out, sizeof(out), &out_len)) {
      close(c);
      continue;
    }

    // Send TLV-framed response back to client
    if (send_frame(c, out, out_len) < 0) {
      close(c);
      continue;
    }

    // Close connection (one request per connection)
    close(c);
  }

  // Unreachable code (infinite loop above)
  // Cleanup would happen here if server had graceful shutdown
  close(s);
  unlink(path);
  return 0;
}
