/* Page reads, writes and syncs on db.data. */
#ifndef MINI_ARIES_DISK_H
#define MINI_ARIES_DISK_H

#include "common.h"

/* Opens (or creates) the data file db.data and stores the fd internally.  */
Status disk_open(const char *path);

/* load the 4kb page from db.data into memory (*out) or return a zeroed page if never written. */
Status disk_read_page(page_id_t page_id, Page *out);

/* Save one 4kb page from memory into db.data (no fysnc; caller must flush WAL upto page_lsn first) */
Status disk_write_page(const Page *page);

/* writes all the pages in the OS page cache in RAM to the SSD using fsync. */
Status disk_sync(void);

/* closes the data file. */
void disk_close(void);

#endif
