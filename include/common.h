/* Shared types, page layout and status codes. */
#ifndef MINI_ARIES_COMMON_H
#define MINI_ARIES_COMMON_H

#include <stdint.h>

#define PAGE_SIZE 4096
#define INVALID_LSN 0

typedef uint64_t lsn_t;
typedef uint32_t page_id_t;
typedef uint32_t tx_id_t;

/* one page denotes one slot in the database which stores one int value. */
typedef struct {
    page_id_t page_id;                 /* which page is this */
    uint32_t  reserved;                /* not used, to fill the 4 byte -> padding */
    lsn_t     page_lsn;                /* LSN of the latest WAL record for this page (Redo only applies LSN > page_lsn) */
    int64_t   value;                   /* actual data in the slot of database. */
    uint8_t   unused[PAGE_SIZE - 24];  /* extra padding of 4096 - 24 bytes as this db is just a example */
} Page;

_Static_assert(sizeof(Page) == PAGE_SIZE, "Page must be exactly PAGE_SIZE bytes");

typedef enum {
    STATUS_OK = 0,
    STATUS_IO_ERROR,
    STATUS_NOT_FOUND,
    STATUS_FULL,
    STATUS_CONFLICT
} Status;

#endif
