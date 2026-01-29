/*
 * framing.h - TLV-based message framing layer for reliable data transmission
 *
 * This module provides a length-prefixed framing protocol (LV encoding,
 * a simplified TLV without the Type field) for sending and receiving
 * complete messages over stream-oriented file descriptors.
 *
 * Frame format: [u32 length in network byte order][payload bytes]
 */

#ifndef FRAMING_H
#define FRAMING_H

#include <stddef.h>
#include <stdint.h>

/*
 * read_full - Read exactly n bytes from file descriptor
 *
 * Handles partial reads and EINTR interruptions. Continues reading
 * until exactly n bytes are received or an error/EOF occurs.
 *
 * Returns:
 *   0  - EOF before any bytes read
 *   1  - Success (exactly n bytes read)
 *  -1  - Error (including partial read followed by EOF)
 */
int read_full(int fd, void *buf, size_t n);

/*
 * write_full - Write exactly n bytes to file descriptor
 *
 * Handles partial writes and EINTR interruptions. Continues writing
 * until exactly n bytes are sent or an error occurs.
 *
 * Returns:
 *   1  - Success (exactly n bytes written)
 *  -1  - Error
 */
int write_full(int fd, const void *buf, size_t n);

/*
 * send_frame - Send a TLV-style framed message
 *
 * Sends a length-prefixed frame: [u32 len in network byte order][payload]
 * The length field allows the receiver to know exactly how many bytes
 * to read for the complete message.
 *
 * Returns:
 *   1  - Success
 *   0  - Peer closed connection
 *  -1  - Error
 */
int send_frame(int fd, const uint8_t *payload, uint32_t len);

/*
 * recv_frame - Receive a TLV-style framed message
 *
 * Reads a length-prefixed frame and allocates a buffer for the payload.
 * The caller is responsible for freeing *payload with free().
 *
 * Returns:
 *   1  - Success (payload allocated and filled)
 *   0  - Clean EOF (connection closed gracefully)
 *  -1  - Error (including length > FRAME_MAX)
 */
int recv_frame(int fd, uint8_t **payload, uint32_t *len);

/*
 * FRAME_MAX - Maximum payload size in bytes
 *
 * Prevents malicious or corrupted length fields from causing
 * excessive memory allocation (DoS protection).
 */
#define FRAME_MAX (1024 * 1024) // 1 MiB

#endif
