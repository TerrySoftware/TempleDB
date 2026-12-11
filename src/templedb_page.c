#include "templedb_page.h"

int tdb_page_size_ok(uint32_t page_size)
{
    return page_size == TDB_PAGE_SIZE;
}

uint64_t tdb_page_offset(uint32_t page_no)
{
    return (uint64_t)page_no * TDB_PAGE_SIZE;
}