/*
 * framing.c - Implementation of TLV-based message framing layer
 *
 * Provides reliable message framing over byte streams using a simple
 * Length-Value (LV) encoding scheme, a variant of TLV without type field.
 */

#define _POSIX_C_SOURCE 200809L
#include "framing.h"

#include <arpa/inet.h> // htonl(), ntohl() for network byte order
#include <errno.h>     // errno, EINTR
#include <stdlib.h>    // malloc(), free()
#include <string.h>    // memcpy()
#include <unistd.h>    // read(), write()

/*
 * read_full - Read exactly n bytes, handling partial reads
 *
 * The read() syscall may return fewer bytes than requested, even on
 * stream sockets. This function loops until all n bytes are received.
 * Essential for reading TLV length fields and payloads reliably.
 */
int read_full(int fd, void *buf, size_t n) {
  uint8_t *p = (uint8_t *)buf;
  size_t off = 0;

  while (off < n) {
    ssize_t r = read(fd, p + off, n - off);
    if (r == 0) {
      // EOF: If no bytes read yet, return 0 (clean EOF).
      // If partial data was read, return -1 (unexpected EOF).
      return (off == 0) ? 0 : -1;
    }
    if (r < 0) {
      // EINTR means interrupted by signal, retry the read
      if (errno == EINTR)
        continue;
      return -1; // Other errors
    }
    off += (size_t)r;
  }
  return 1; // Success: all n bytes read
}

/*
 * write_full - Write exactly n bytes, handling partial writes
 *
 * The write() syscall may write fewer bytes than requested.
 * This function loops until all n bytes are sent.
 * Essential for sending complete TLV frames atomically.
 */
int write_full(int fd, const void *buf, size_t n) {
  const uint8_t *p = (const uint8_t *)buf;
  size_t off = 0;

  while (off < n) {
    ssize_t r = write(fd, p + off, n - off);
    if (r < 0) {
      // EINTR means interrupted by signal, retry the write
      if (errno == EINTR)
        continue;
      return -1; // Other errors
    }
    off += (size_t)r;
  }
  return 1; // Success: all n bytes written
}

/*
 * send_frame - Send a TLV-style framed message
 *
 * Frame format: [4-byte length (network order)][payload bytes]
 *
 * The length field is converted to network byte order (big-endian)
 * using htonl() to ensure cross-platform compatibility. This follows
 * the TLV pattern's Length field semantics.
 */
int send_frame(int fd, const uint8_t *payload, uint32_t len) {
  // Convert length to network byte order (big-endian)
  uint32_t be_len = htonl(len);

  // Send the 4-byte length prefix (TLV's "Length" field)
  if (write_full(fd, &be_len, sizeof(be_len)) < 0)
    return -1;

  // If no payload, we're done (zero-length frame is valid)
  if (len == 0)
    return 1;

  // Send the payload (TLV's "Value" field)
  if (write_full(fd, payload, len) < 0)
    return -1;

  return 1; // Success
}

/*
 * recv_frame - Receive a TLV-style framed message
 *
 * Reads frame format: [4-byte length (network order)][payload bytes]
 *
 * Steps:
 * 1. Read 4-byte length field (TLV's "Length")
 * 2. Convert from network byte order to host order
 * 3. Validate length against FRAME_MAX (DoS protection)
 * 4. Allocate buffer and read payload (TLV's "Value")
 *
 * The caller must free() the allocated *payload buffer.
 */
int recv_frame(int fd, uint8_t **payload, uint32_t *len) {
  // Initialize outputs to safe values
  *payload = NULL;
  *len = 0;

  // Read the 4-byte length prefix (TLV's "Length" field)
  uint32_t be_len = 0;
  int r = read_full(fd, &be_len, sizeof(be_len));
  if (r == 0)
    return 0; // Clean EOF: peer closed connection gracefully
  if (r < 0)
    return -1; // Error or unexpected EOF

  // Convert from network byte order to host byte order
  uint32_t n = ntohl(be_len);

  // Validate length to prevent excessive allocation (security check)
  if (n > FRAME_MAX)
    return -1; // Reject frames larger than 1 MiB

  // Allocate buffer for payload (TLV's "Value" field)
  uint8_t *buf = NULL;
  if (n > 0) {
    buf = (uint8_t *)malloc(n);
    if (!buf)
      return -1; // Allocation failed

    // Read the payload bytes
    if (read_full(fd, buf, n) < 0) {
      free(buf); // Clean up on error
      return -1;
    }
  }

  // Return the allocated payload and its length
  *payload = buf;
  *len = n;
  return 1; // Success
}
