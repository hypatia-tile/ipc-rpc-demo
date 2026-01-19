#define _POSIX_C_SOURCE 200809L
#include "framing.h"

#include <arpa/inet.h>
#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

int read_full(int fd, void *buf, size_t n) {
  uint8_t *p = (uint8_t *)buf;
  size_t off = 0;

  while (off < n) {
    ssize_t r = read(fd, p + off, n - off);
    if (r == 0) {
      // EOF
      return (off == 0) ? 0 : -1;
    }
    if (r < 0) {
      if (errno == EINTR)
        continue;
      return -1;
    }
    off += (size_t)r;
  }
  return 1;
}

int write_full(int fd, const void *buf, size_t n) {
  const uint8_t *p = (const uint8_t *)buf;
  size_t off = 0;

  while (off < n) {
    ssize_t r = write(fd, p + off, n - off);
    if (r < 0) {
      if (errno == EINTR)
        continue;
      return -1;
    }
    off += (size_t)r;
  }
  return 1;
}

int send_frame(int fd, const uint8_t *payload, uint32_t len) {
  uint32_t be_len = htonl(len);
  if (write_full(fd, &be_len, sizeof(be_len)) < 0)
    return -1;
  if (len == 0)
    return 1;
  if (write_full(fd, payload, len) < 0)
    return -1;
  return 1;
}

int recv_frame(int fd, uint8_t **payload, uint32_t *len) {
  *payload = NULL;
  *len = 0;

  uint32_t be_len = 0;
  int r = read_full(fd, &be_len, sizeof(be_len));
  if (r == 0)
    return 0; // clean EOF
  if (r < 0)
    return -1;

  uint32_t n = ntohl(be_len);
  if (n > FRAME_MAX)
    return -1;

  uint8_t *buf = NULL;
  if (n > 0) {
    buf = (uint8_t *)malloc(n);
    if (!buf)
      return -1;

    if (read_full(fd, buf, n) < 0) {
      free(buf);
      return -1;
    }
  }

  *payload = buf;
  *len = n;
  return 1;
}
