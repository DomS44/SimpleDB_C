#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <errno.h>
#include "pager.h"

Pager* pager_open(const char* filename){
    int fd = open(filename, O_RDWR | O_CREAT, S_IWUSR | S_IRUSR);
    if(fd == -1){
        fprintf(stderr, "Unable to open file %s: %s\n", filename, strerror(errno));
        exit(EXIT_FAILURE);
    }

    off_t file_length = lseek(fd, 0, SEEK_END);
    if(file_length == -1){
        fprintf(stderr, "Could not determine file size for %s: %s\n", filename, strerror(errno));
        close(fd);
        exit(EXIT_FAILURE);
    }
    if(file_length > (off_t)TABLE_MAX_PAGES * PAGE_SIZE){
        fprintf(stderr, "DB file %s exceeds maximum table size.\n", filename);
        close(fd);
        exit(EXIT_FAILURE);
    }

    Pager* pager = malloc(sizeof(Pager));
    if(pager == NULL){
        fprintf(stderr, "Memory allocation failed for Pager\n");
        close(fd);
        exit(EXIT_FAILURE);
    }

    pager->file_descriptor = fd;
    pager->file_length = (uint32_t)file_length;
    pager->num_pages = (uint32_t)(file_length / PAGE_SIZE);

    if(file_length % PAGE_SIZE != 0){
        pager->num_pages++;
    }
    for(uint32_t i = 0; i < TABLE_MAX_PAGES; ++i){
        pager->pages[i] = NULL;
    }
    return pager;
}

void* pager_get_page(Pager* pager, uint32_t page_num){
    if(page_num >= TABLE_MAX_PAGES){
        fprintf(stderr, "Tried to fetch page number out of bounds. %u >= %d\n", page_num, TABLE_MAX_PAGES);
        exit(EXIT_FAILURE);
    }
    if(pager->pages[page_num] != NULL){
        return pager->pages[page_num];
    } else {
        void* page = calloc(1, PAGE_SIZE);
        if(page == NULL){
            fprintf(stderr, "Memory allocation failed for page\n");
            exit(EXIT_FAILURE);
        }
        if(page_num < pager->num_pages){
            off_t offset = lseek(pager->file_descriptor, page_num * PAGE_SIZE, SEEK_SET);
            if(offset == -1){
                fprintf(stderr, "Error seeking to page %d: %s\n", page_num, strerror(errno));
                free(page);
                exit(EXIT_FAILURE);
            }
            ssize_t bytes_read = read(pager->file_descriptor, page, PAGE_SIZE);
            if(bytes_read == -1){
                fprintf(stderr, "Error reading page %u: %s\n", page_num, strerror(errno));
                free(page);
                exit(EXIT_FAILURE);
            }
        }
        return pager->pages[page_num] = page;
    }
}

void pager_flush(Pager* pager, uint32_t page_num, uint32_t size){
    if(page_num >= TABLE_MAX_PAGES){
        fprintf(stderr, "Tried to flush page number out of bounds. %u >= %d\n", page_num, TABLE_MAX_PAGES);
        exit(EXIT_FAILURE);
    }
    if(pager->pages[page_num] == NULL){
        fprintf(stderr, "Tried to flush null page\n");
        exit(EXIT_FAILURE);
    }

    off_t offset = lseek(pager->file_descriptor, page_num * PAGE_SIZE, SEEK_SET);
        if(offset == -1){
            fprintf(stderr, "Error seeking to page %u: %s\n", page_num, strerror(errno));
            free(pager->pages[page_num]);
            exit(EXIT_FAILURE);
        }
    ssize_t bytes_written = write(pager->file_descriptor, pager->pages[page_num], size);
        if(bytes_written == -1){
            fprintf(stderr, "Error writing page %u: %s\n", page_num, strerror(errno));
            free(pager->pages[page_num]);
            exit(EXIT_FAILURE);
        }
        if((size_t)bytes_written != size){
            fprintf(stderr, "Error writing page %u: wrote %zd bytes, expected %u bytes\n", page_num, bytes_written, size);
            free(pager->pages[page_num]);
            exit(EXIT_FAILURE);
        }
}