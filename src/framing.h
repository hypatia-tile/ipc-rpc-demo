#ifndef FRAMING_H
#define FRAMING_H

#include <stddef.h>
#include <stdint.h>

// Read exactly n bytes unless EOF/error.
// Returns 0 on EOF before any bytes read, 1 on success, -1 on error.
int read_full(int fd, void *buf, size_t n);

// Write exactly n bytes or error.
// Returns 1 on success, -1 on error.
int write_full(int fd, const void *buf, size_t n);

// Send a single framed message: [u32 len][payload bytes]
// Returns 1 on success, 0 if peer closed, -1 on error.
int send_frame(int fd, const uint8_t *payload, uint32_t len);

// Receive a single framed message.
// Allocates *payload with malloc; caller must free.
// Returns 1 on success, 0 on clean EOF, -1 on error.
int recv_frame(int fd, uint8_t **payload, uint32_t *len);

// Max payload size guard (prevents absurd allocations)
#define FRAME_MAX (1024 * 1024) // 1 MiB

#endif
