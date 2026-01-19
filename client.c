#define _POSIX_C_SOURCE 200809L
#include "framing.h"
#include "protocol.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>

static void die(const char *msg) {
  perror(msg);
  exit(1);
}

int main(int argc, char **argv) {
  if (argc != 3) {
    fprintf(stderr, "usage: %s <a> <b>\n", argv[0]);
    return 2;
  }

  int32_t a = (int32_t)strtol(argv[1], NULL, 10);
  int32_t b = (int32_t)strtol(argv[2], NULL, 10);

  int s = socket(AF_UNIX, SOCK_STREAM, 0);
  if (s < 0)
    die("socket");

  struct sockaddr_un addr;
  memset(&addr, 0, sizeof(addr));
  addr.sun_family = AF_UNIX;
  strncpy(addr.sun_path, "./rpc.sock", sizeof(addr.sun_path) - 1);

  if (connect(s, (struct sockaddr *)&addr, sizeof(addr)) < 0)
    die("connect");

  Request req = {.opcode = OP_ADD, .a = a, .b = b};
  uint8_t payload[16];
  uint32_t plen = 0;

  if (!encode_request(&req, payload, sizeof(payload), &plen)) {
    fprintf(stderr, "encode_request failed\n");
    close(s);
    return 1;
  }

  if (send_frame(s, payload, plen) < 0)
    die("send_frame");

  uint8_t *resp_bytes = NULL;
  uint32_t resp_len = 0;

  int r = recv_frame(s, &resp_bytes, &resp_len);
  if (r <= 0)
    die("recv_frame");

  Response resp;
  if (!decode_response(resp_bytes, resp_len, &resp)) {
    fprintf(stderr, "decode_response failed\n");
    free(resp_bytes);
    close(s);
    return 1;
  }

  free(resp_bytes);
  close(s);

  if (resp.status == ST_OK) {
    printf("%d\n", resp.result);
    return 0;
  } else {
    fprintf(stderr, "server error\n");
    return 1;
  }
}
