/*
 * protocol.c - Implementation of TLV-like RPC protocol encoding/decoding
 *
 * Provides binary serialization for RPC messages using network byte order.
 * Each message type (Request/Response) has a fixed-size binary format,
 * similar to TLV encoding but with predetermined field sizes.
 */

#include "protocol.h"
#include <arpa/inet.h> // htonl(), ntohl() for network byte order conversion
#include <string.h>    // memcpy()

/*
 * put_u8 - Write a single byte to buffer and advance pointer
 *
 * Helper for TLV-like encoding of fixed-size fields.
 */
static void put_u8(uint8_t **p, uint8_t x) {
  **p = x;
  (*p)++;
}

/*
 * put_i32 - Write a 4-byte signed integer in network byte order
 *
 * Converts the integer to network byte order (big-endian) before
 * writing. This ensures cross-platform compatibility in TLV encoding.
 */
static void put_i32(uint8_t **p, int32_t x) {
  uint32_t u = htonl((uint32_t)x); // Convert to network byte order
  memcpy(*p, &u, 4);               // Write 4 bytes
  *p += 4;                         // Advance pointer
}

/*
 * get_u8 - Read a single byte from buffer and advance pointer
 *
 * Helper for TLV-like decoding with bounds checking.
 * Returns 1 on success, 0 if insufficient bytes remain.
 */
static int get_u8(const uint8_t **p, const uint8_t *end, uint8_t *x) {
  if (*p + 1 > end)
    return 0; // Not enough bytes
  *x = **p;
  (*p)++;
  return 1;
}

/*
 * get_i32 - Read a 4-byte signed integer from network byte order
 *
 * Reads 4 bytes and converts from network byte order (big-endian)
 * to host byte order. Helper for TLV-like decoding.
 * Returns 1 on success, 0 if insufficient bytes remain.
 */
static int get_i32(const uint8_t **p, const uint8_t *end, int32_t *x) {
  if (*p + 4 > end)
    return 0; // Not enough bytes
  uint32_t u;
  memcpy(&u, *p, 4);      // Read 4 bytes
  *p += 4;                // Advance pointer
  *x = (int32_t)ntohl(u); // Convert from network byte order
  return 1;
}

/*
 * encode_request - Encode Request struct to binary TLV-like format
 *
 * Wire format (9 bytes total):
 *   [u8 opcode][i32 a][i32 b]
 *
 * All integers are converted to network byte order (big-endian).
 * This fixed-size encoding simplifies parsing and validation.
 */
int encode_request(const Request *req, uint8_t *out, size_t out_cap,
                   uint32_t *out_len) {
  (void)out_cap;
  // Fixed size: 1 byte (opcode) + 4 bytes (a) + 4 bytes (b) = 9 bytes
  if (out_cap < 9)
    return 0; // Buffer too small

  uint8_t *p = out;
  put_u8(&p, req->opcode); // Byte 0: opcode (TLV "Type" equivalent)
  put_i32(&p, req->a);     // Bytes 1-4: first operand
  put_i32(&p, req->b);     // Bytes 5-8: second operand
  *out_len = 9;
  return 1; // Success
}

/*
 * decode_request - Decode binary TLV-like format to Request struct
 *
 * Parses wire format: [u8 opcode][i32 a][i32 b]
 *
 * Validates that:
 * 1. Buffer contains enough bytes for all fields
 * 2. No extra bytes remain after parsing (prevents malformed messages)
 *
 * All integers are converted from network byte order to host byte order.
 */
int decode_request(const uint8_t *in, uint32_t in_len, Request *out) {
  const uint8_t *p = in;
  const uint8_t *end = in + in_len;

  // Read opcode (byte 0)
  if (!get_u8(&p, end, &out->opcode))
    return 0; // Insufficient bytes

  // Read operand a (bytes 1-4)
  if (!get_i32(&p, end, &out->a))
    return 0; // Insufficient bytes

  // Read operand b (bytes 5-8)
  if (!get_i32(&p, end, &out->b))
    return 0; // Insufficient bytes

  // Ensure we consumed exactly 9 bytes (no trailing data)
  return (p == end);
}

/*
 * encode_response - Encode Response struct to binary TLV-like format
 *
 * Wire format (5 bytes total):
 *   [u8 status][i32 result]
 *
 * The status byte indicates success/failure, and the result contains
 * the operation's return value (meaningful only when status is ST_OK).
 */
int encode_response(const Response *res, uint8_t *out, size_t out_cap,
                    uint32_t *out_len) {
  // Fixed size: 1 byte (status) + 4 bytes (result) = 5 bytes
  if (out_cap < 5)
    return 0; // Buffer too small

  uint8_t *p = out;
  put_u8(&p, res->status);  // Byte 0: status code
  put_i32(&p, res->result); // Bytes 1-4: result value
  *out_len = 5;
  return 1; // Success
}

/*
 * decode_response - Decode binary TLV-like format to Response struct
 *
 * Parses wire format: [u8 status][i32 result]
 *
 * Validates that:
 * 1. Buffer contains enough bytes for all fields
 * 2. No extra bytes remain after parsing
 *
 * The result field is converted from network byte order to host byte order.
 */
int decode_response(const uint8_t *in, uint32_t in_len, Response *out) {
  const uint8_t *p = in;
  const uint8_t *end = in + in_len;

  // Read status code (byte 0)
  if (!get_u8(&p, end, &out->status))
    return 0; // Insufficient bytes

  // Read result value (bytes 1-4)
  if (!get_i32(&p, end, &out->result))
    return 0; // Insufficient bytes

  // Ensure we consumed exactly 5 bytes (no trailing data)
  return (p == end);
}
