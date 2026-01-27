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

int main(void) {
  const char *path = "./rpc.sock";
  unlink(path);

  int s = socket(AF_UNIX, SOCK_STREAM, 0);
  if (s < 0)
    die("socket");

  struct sockaddr_un addr;
  memset(&addr, 0, sizeof(addr));
  addr.sun_family = AF_UNIX;
  strncpy(addr.sun_path, path, sizeof(addr.sun_path) - 1);

  if (bind(s, (struct sockaddr *)&addr, sizeof(addr)) < 0)
    die("bind");
  if (listen(s, 16) < 0)
    die("listen");

  printf("server: listening on %s\n", path);
  fflush(stdout);

  for (;;) {
    int c = accept(s, NULL, NULL);
    if (c < 0)
      die("accept");

    uint8_t *msg = NULL;
    uint32_t len = 0;

    int r = recv_frame(c, &msg, &len);
    if (r <= 0) {
      close(c);
      free(msg);
      continue;
    }

    Request req;
    Response res;

    if (!decode_request(msg, len, &req)) {
      res.status = ST_ERR;
      res.result = 0;
    } else if (req.opcode == OP_ADD) {
      res.status = ST_OK;
      res.result = req.a + req.b;
    } else {
      res.status = ST_ERR;
      res.result = 0;
    }

    free(msg);

    uint8_t out[16];
    uint32_t out_len = 0;
    if (!encode_response(&res, out, sizeof(out), &out_len)) {
      close(c);
      continue;
    }

    if (send_frame(c, out, out_len) < 0) {
      close(c);
      continue;
    }

    close(c);
  }

  // unreachable
  close(s);
  unlink(path);
  return 0;
}
