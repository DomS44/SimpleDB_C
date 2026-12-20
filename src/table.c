#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "table.h"

Table* new_table(){
    Table* table = malloc(sizeof(Table));
    table->num_rows = 0;
    for(int i = 0; i < TABLE_MAX_PAGES; ++i){
        table->pages[i] = NULL;
    }
    return table;
}

void free_table(Table* table){
    for(int i = 0; i < TABLE_MAX_PAGES; ++i){
        free(table->pages[i]);
    }
    free(table);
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
    void* page = table->pages[page_num];
    if(page == NULL){
        page = malloc(PAGE_SIZE);
        table->pages[page_num] = page;
    }
    uint32_t row_offset = row_num % PAGE_MAX_ROWS;
    uint32_t byte_offset = row_offset * ROW_SIZE;
    return (char*)page + byte_offset;
}

void print_row(Row* row){
    printf("(%u, %s, %s)\n", row->id, row->username, row->email);
}
