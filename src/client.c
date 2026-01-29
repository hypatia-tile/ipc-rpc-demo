/*
 * client.c - RPC client using TLV-based framing and protocol
 *
 * This client connects to the RPC server, sends a request using
 * TLV-framed messages, and receives a response.
 *
 * Architecture:
 * 1. TLV Framing Layer (framing.h) - Reliable message boundaries
 * 2. RPC Protocol Layer (protocol.h) - Request/Response encoding
 * 3. Application Layer (this file) - User interface
 *
 * Usage: ./client <a> <b>
 *   Sends ADD request and prints the result.
 */

#define _POSIX_C_SOURCE 200809L
#include "framing.h"
#include "protocol.h"

#include <stdio.h>      // printf(), fprintf()
#include <stdlib.h>     // exit(), strtol()
#include <string.h>     // memset(), strncpy()
#include <sys/socket.h> // socket(), connect()
#include <sys/un.h>     // struct sockaddr_un, AF_UNIX
#include <unistd.h>     // close()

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
 * main - RPC client entry point
 *
 * Connects to the server, sends an ADD request using TLV-framed messages,
 * and prints the result.
 */
int main(int argc, char **argv) {
  // Parse command-line arguments
  if (argc != 3) {
    fprintf(stderr, "usage: %s <a> <b>\n", argv[0]);
    return 2;
  }

  // Convert arguments to integers
  int32_t a = (int32_t)strtol(argv[1], NULL, 10);
  int32_t b = (int32_t)strtol(argv[2], NULL, 10);

  // Create Unix domain socket
  int s = socket(AF_UNIX, SOCK_STREAM, 0);
  if (s < 0)
    die("socket");

  // Configure server address
  struct sockaddr_un addr;
  memset(&addr, 0, sizeof(addr));
  addr.sun_family = AF_UNIX;
  strncpy(addr.sun_path, "./rpc.sock", sizeof(addr.sun_path) - 1);

  // Connect to server
  if (connect(s, (struct sockaddr *)&addr, sizeof(addr)) < 0)
    die("connect");

  // Build RPC request (opcode acts as TLV "Type" field)
  Request req = {.opcode = OP_ADD, .a = a, .b = b};
  uint8_t payload[16];
  uint32_t plen = 0;

  // Encode request to binary TLV-like format
  if (!encode_request(&req, payload, sizeof(payload), &plen)) {
    fprintf(stderr, "encode_request failed\n");
    close(s);
    return 1;
  }

  // Send TLV-framed request to server
  if (send_frame(s, payload, plen) < 0)
    die("send_frame");

  // Receive TLV-framed response from server
  uint8_t *resp_bytes = NULL;
  uint32_t resp_len = 0;

  int r = recv_frame(s, &resp_bytes, &resp_len);
  if (r <= 0)
    die("recv_frame");

  // Decode response from binary TLV-like format
  Response resp;
  if (!decode_response(resp_bytes, resp_len, &resp)) {
    fprintf(stderr, "decode_response failed\n");
    free(resp_bytes);
    close(s);
    return 1;
  }

  // Clean up
  free(resp_bytes);
  close(s);

  // Print result based on response status
  if (resp.status == ST_OK) {
    printf("%d\n", resp.result);
    return 0;
  } else {
    fprintf(stderr, "server error\n");
    return 1;
  }
}
