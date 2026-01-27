#ifndef PROTOCOL_H
#define PROTOCOL_H

#include <stddef.h>
#include <stdint.h>

// Very small "RPC" protocol:
// Request:  [u8 opcode][i32 a][i32 b]
// Response: [u8 status][i32 result]
// status: 0 = OK, 1 = ERROR

enum { OP_ADD = 1 };
enum { ST_OK = 0, ST_ERR = 1 };

typedef struct {
  uint8_t opcode;
  int32_t a;
  int32_t b;
} Request;

typedef struct {
  uint8_t status;
  int32_t result;
} Response;

// Encode/decode into/from a byte buffer.
// Returns 1 on success, 0 on invalid input.
int encode_request(const Request *req, uint8_t *out, size_t out_cap,
                   uint32_t *out_len);
int decode_request(const uint8_t *in, uint32_t in_len, Request *out);

int encode_response(const Response *res, uint8_t *out, size_t out_cap,
                    uint32_t *out_len);
int decode_response(const uint8_t *in, uint32_t in_len, Response *out);

#endif
