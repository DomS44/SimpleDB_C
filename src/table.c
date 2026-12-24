#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "table.h"

void db_open(Table* table, const char* filename){
    table->pager = pager_open(filename);
    uint32_t num_full_pages = table->pager->file_length / PAGE_SIZE;
    uint32_t tail_bytes = table->pager->file_length % PAGE_SIZE; 
    if (num_full_pages > TABLE_MAX_PAGES ||
        (num_full_pages == TABLE_MAX_PAGES && tail_bytes > 0)) {
        fprintf(stderr, "DB file exceeds maximum table size.\n");
        exit(EXIT_FAILURE);
    }
    if(tail_bytes % ROW_SIZE != 0){
        fprintf(stderr, "DB file is not a whole number of rows. Corrupt file.\n");
        exit(EXIT_FAILURE);
    }
    uint32_t num_rows = num_full_pages * PAGE_MAX_ROWS + tail_bytes / ROW_SIZE;
    table->num_rows = num_rows;
}

void db_close(Table* table){
    Pager* pager = table->pager;
    uint32_t num_full_pages = table->num_rows / PAGE_MAX_ROWS;
    uint32_t tail_rows = table->num_rows % PAGE_MAX_ROWS;
    for(uint32_t i = 0; i < num_full_pages; ++i){
        if(pager->pages[i] != NULL){
            pager_flush(pager, i, PAGE_SIZE);
            free(pager->pages[i]);
            pager->pages[i] = NULL;
        }
    }
    if(tail_rows > 0){
        uint32_t page_num = num_full_pages;
        if(pager->pages[page_num] != NULL){
            pager_flush(pager, page_num, tail_rows * ROW_SIZE);
            free(pager->pages[page_num]);
            pager->pages[page_num] = NULL;
        }
    }

    int fsync_result = fsync(pager->file_descriptor);
    if(fsync_result == -1){
        perror("Error syncing db file");
        exit(EXIT_FAILURE);
    }
    int close_result = close(pager->file_descriptor);
    if(close_result == -1){
        perror("Error closing db file");
        exit(EXIT_FAILURE);
    }

    for(uint32_t i = 0; i < TABLE_MAX_PAGES; ++i){
        if(pager->pages[i] != NULL){
            free(pager->pages[i]);
            pager->pages[i] = NULL;
        }
    }
    free(pager);
    table->pager = NULL;
}

void serialize_row(Row* source, void* destination){
    memcpy((char*)destination + ID_OFFSET, &(source->id), ID_SIZE);
    memcpy((char*)destination + USERNAME_OFFSET, &(source->username), USERNAME_SIZE);
    memcpy((char*)destination + EMAIL_OFFSET, &(source->email), EMAIL_SIZE);
}

void deserialize_row(void* source, Row* destination){
    memcpy(&(destination->id), (char*)source + ID_OFFSET, ID_SIZE);
    memcpy(&(destination->username), (char*)source + USERNAME_OFFSET, USERNAME_SIZE);
    memcpy(&(destination->email), (char*)source + EMAIL_OFFSET, EMAIL_SIZE);
}

void* row_slot(Table* table, uint32_t row_num){
    uint32_t page_num = row_num / PAGE_MAX_ROWS;
    void* page = pager_get_page(table->pager, page_num);
    uint32_t row_offset = row_num % PAGE_MAX_ROWS;
    uint32_t byte_offset = row_offset * ROW_SIZE;
    return (char*)page + byte_offset;
}

void print_row(Row* row){
    printf("(%u, %s, %s)\n", row->id, row->username, row->email);
}
