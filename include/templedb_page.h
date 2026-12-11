#ifndef TEMPLEDB_PAGE_H
#define TEMPLEDB_PAGE_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Page size is fixed: every .tbd file uses 4 KB pages (= Linux memory page). */
#define TDB_PAGE_SIZE 4096u

/* 1 if page_size is the supported page size (4096), otherwise 0.
 * Use it to validate the page_size field read from a file header. */
int tdb_page_size_ok(uint32_t page_size);

/* Byte offset of a page in the file: page_no * TDB_PAGE_SIZE (64-bit, no overflow). */
uint64_t tdb_page_offset(uint32_t page_no);

#ifdef __cplusplus
}
#endif
#endif