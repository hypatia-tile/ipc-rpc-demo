/*
 * protocol.h - RPC protocol definition using TLV-like binary encoding
 *
 * This module defines a simple RPC protocol that is sent over the
 * TLV framing layer. Each RPC message (request/response) is itself
 * encoded in a TLV-like binary format with fixed-size fields.
 *
 * Protocol wire format:
 * - Request:  [u8 opcode][i32 a][i32 b]         (9 bytes total)
 * - Response: [u8 status][i32 result]           (5 bytes total)
 *
 * All multi-byte integers use network byte order (big-endian).
 */

#ifndef PROTOCOL_H
#define PROTOCOL_H

#include <stddef.h>
#include <stdint.h>

/*
 * Operation codes (TLV "Type" field equivalent for RPC operations)
 */
enum { OP_ADD = 1 }; // Addition operation: result = a + b

/*
 * Response status codes
 */
enum {
  ST_OK = 0, // Operation succeeded
  ST_ERR = 1 // Operation failed (invalid opcode, etc.)
};

/*
 * Request - RPC request message structure
 *
 * Wire format (9 bytes total):
 *   [u8 opcode][i32 a][i32 b]
 *
 * The opcode acts like a TLV "Type" field, indicating which RPC
 * operation to perform. Parameters a and b are operation-specific.
 */
typedef struct {
  uint8_t opcode; // Operation to perform (e.g., OP_ADD)
  int32_t a;      // First operand
  int32_t b;      // Second operand
} Request;

/*
 * Response - RPC response message structure
 *
 * Wire format (5 bytes total):
 *   [u8 status][i32 result]
 *
 * The status indicates success/failure, and result contains the
 * operation-specific return value.
 */
typedef struct {
  uint8_t status; // Status code (ST_OK or ST_ERR)
  int32_t result; // Operation result (meaningful only if ST_OK)
} Response;

/*
 * encode_request - Serialize Request to binary format (TLV-like encoding)
 *
 * Encodes a Request struct into binary wire format using network byte order.
 * The output is suitable for transmission via the framing layer.
 *
 * Returns: 1 on success, 0 if buffer too small
 */
int encode_request(const Request *req, uint8_t *out, size_t out_cap,
                   uint32_t *out_len);

/*
 * decode_request - Deserialize Request from binary format (TLV-like decoding)
 *
 * Decodes a binary message into a Request struct, converting from
 * network byte order to host byte order.
 *
 * Returns: 1 on success, 0 on invalid/malformed input
 */
int decode_request(const uint8_t *in, uint32_t in_len, Request *out);

/*
 * encode_response - Serialize Response to binary format (TLV-like encoding)
 *
 * Encodes a Response struct into binary wire format using network byte order.
 *
 * Returns: 1 on success, 0 if buffer too small
 */
int encode_response(const Response *res, uint8_t *out, size_t out_cap,
                    uint32_t *out_len);

/*
 * decode_response - Deserialize Response from binary format (TLV-like decoding)
 *
 * Decodes a binary message into a Response struct, converting from
 * network byte order to host byte order.
 *
 * Returns: 1 on success, 0 on invalid/malformed input
 */
int decode_response(const uint8_t *in, uint32_t in_len, Response *out);

#endif
