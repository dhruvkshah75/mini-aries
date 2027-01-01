/* Reads and writes fixed-size pages in db.data. */
#include "disk.h"

#include <fcntl.h>
#include <string.h>
#include <unistd.h>

/* file descriptor for the db file, or -1 when closed. */
static int data_fd = -1;

/* returns the offset of the byte where the page starts. */
static off_t page_offset(page_id_t page_id) {
    return (off_t)page_id * PAGE_SIZE;
}

/* Opens the data file, keeping any pages already in it. */
Status disk_open(const char *path) {
    data_fd = open(path, O_RDWR | O_CREAT, 0644);
    return data_fd < 0 ? STATUS_IO_ERROR : STATUS_OK;
}

/* Reads one page from the file into memory. */
Status disk_read_page(page_id_t page_id, Page *out) {
    /* Start from an empty page: value = 0, page_lsn = 0. */
    memset(out, 0, sizeof(*out));

    /* n == 0 means the page was never saved, which is not an error. */
    ssize_t n = pread(data_fd, out, PAGE_SIZE, page_offset(page_id));
    if (n != 0 && n != PAGE_SIZE) {
        return STATUS_IO_ERROR;
    }

    /* An empty page has page_id = 0, so set the real one. */
    out->page_id = page_id;
    return STATUS_OK;
}

/* Writes one whole page; its page_id decides where it goes. */
Status disk_write_page(const Page *page) {
    ssize_t n = pwrite(data_fd, page, PAGE_SIZE, page_offset(page->page_id));
    return n == PAGE_SIZE ? STATUS_OK : STATUS_IO_ERROR;
}

/* Forces written pages out of the kernel page cache onto the disk. */
Status disk_sync(void) {
    return fsync(data_fd) == 0 ? STATUS_OK : STATUS_IO_ERROR;
}

/* Closes the file and marks it closed. */
void disk_close(void) {
    if (data_fd >= 0) {
        close(data_fd);
        data_fd = -1;
    }
}