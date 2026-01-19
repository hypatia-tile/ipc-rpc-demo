#include "protocol.h"
#include <arpa/inet.h>
#include <string.h>

static void put_u8(uint8_t **p, uint8_t x) {
  **p = x;
  (*p)++;
}
static void put_i32(uint8_t **p, int32_t x) {
  uint32_t u = htonl((uint32_t)x);
  memcpy(*p, &u, 4);
  *p += 4;
}

static int get_u8(const uint8_t **p, const uint8_t *end, uint8_t *x) {
  if (*p + 1 > end)
    return 0;
  *x = **p;
  (*p)++;
  return 1;
}
static int get_i32(const uint8_t **p, const uint8_t *end, int32_t *x) {
  if (*p + 4 > end)
    return 0;
  uint32_t u;
  memcpy(&u, *p, 4);
  *p += 4;
  *x = (int32_t)ntohl(u);
  return 1;
}

int encode_request(const Request *req, uint8_t *out, size_t out_cap,
                   uint32_t *out_len) {
  (void)out_cap;
  // fixed size: 1 + 4 + 4 = 9
  if (out_cap < 9)
    return 0;
  uint8_t *p = out;
  put_u8(&p, req->opcode);
  put_i32(&p, req->a);
  put_i32(&p, req->b);
  *out_len = 9;
  return 1;
}

int decode_request(const uint8_t *in, uint32_t in_len, Request *out) {
  const uint8_t *p = in;
  const uint8_t *end = in + in_len;
  if (!get_u8(&p, end, &out->opcode))
    return 0;
  if (!get_i32(&p, end, &out->a))
    return 0;
  if (!get_i32(&p, end, &out->b))
    return 0;
  return (p == end);
}

int encode_response(const Response *res, uint8_t *out, size_t out_cap,
                    uint32_t *out_len) {
  // fixed size: 1 + 4 = 5
  if (out_cap < 5)
    return 0;
  uint8_t *p = out;
  put_u8(&p, res->status);
  put_i32(&p, res->result);
  *out_len = 5;
  return 1;
}

int decode_response(const uint8_t *in, uint32_t in_len, Response *out) {
  const uint8_t *p = in;
  const uint8_t *end = in + in_len;
  if (!get_u8(&p, end, &out->status))
    return 0;
  if (!get_i32(&p, end, &out->result))
    return 0;
  return (p == end);
}
