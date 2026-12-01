#ifndef MP3TAG_H
#define MP3TAG_H

#include <stddef.h>
#include <stdint.h>

#define TAG_SIZE 10
#define MAX_TEXT 4096

typedef struct {
    char id[5];
    uint32_t size;
    uint16_t flags;
    size_t data_offset;
} ID3Frame;

typedef struct {
    unsigned char *data;
    size_t size;
    size_t tag_size;
    int version_major;
} MP3File;

int mp3_load(const char *filename, MP3File *mp3);
void mp3_free(MP3File *mp3);
int mp3_read_tags(const char *filename);
int mp3_edit_tag(const char *filename, char option, const char *value);

void print_help(const char *program);
void print_version(void);

#endif
