#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <ctype.h>
#include <errno.h>
#include "mp3tag.h"

static uint32_t be32(const unsigned char *p)
{
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) |
           ((uint32_t)p[2] << 8) | p[3];
}

static uint32_t syncsafe32(const unsigned char *p)
{
    return ((uint32_t)(p[0] & 0x7f) << 21) |
           ((uint32_t)(p[1] & 0x7f) << 14) |
           ((uint32_t)(p[2] & 0x7f) << 7) | (p[3] & 0x7f);
}

static void put_be32(unsigned char *p, uint32_t n)
{
    p[0] = (unsigned char)(n >> 24);
    p[1] = (unsigned char)(n >> 16);
    p[2] = (unsigned char)(n >> 8);
    p[3] = (unsigned char)n;
}

static void put_syncsafe(unsigned char *p, uint32_t n)
{
    p[0] = (unsigned char)((n >> 21) & 0x7f);
    p[1] = (unsigned char)((n >> 14) & 0x7f);
    p[2] = (unsigned char)((n >> 7) & 0x7f);
    p[3] = (unsigned char)(n & 0x7f);
}

static int is_frame_id(const unsigned char *p, int n)
{
    int i;
    for (i = 0; i < n; ++i) {
        if (!(isalnum((unsigned char)p[i]) || p[i] == ' ')) return 0;
    }
    return 1;
}

int mp3_load(const char *filename, MP3File *mp3)
{
    FILE *fp;
    long length;
    size_t got;

    memset(mp3, 0, sizeof(*mp3));
    fp = fopen(filename, "rb");
    if (!fp) {
        fprintf(stderr, "ERROR: Cannot open '%s': %s\n", filename, strerror(errno));
        return -1;
    }

    if (fseek(fp, 0, SEEK_END) != 0) {
        fclose(fp);
        return -1;
    }
    length = ftell(fp);
    if (length < 0) {
        fclose(fp);
        return -1;
    }
    rewind(fp);

    mp3->size = (size_t)length;
    mp3->data = (unsigned char *)malloc(mp3->size ? mp3->size : 1);
    if (!mp3->data) {
        fclose(fp);
        fprintf(stderr, "ERROR: Memory allocation failed\n");
        return -1;
    }

    got = fread(mp3->data, 1, mp3->size, fp);
    fclose(fp);

    if (got != mp3->size) {
        free(mp3->data);
        memset(mp3, 0, sizeof(*mp3));
        fprintf(stderr, "ERROR: Could not read complete MP3 file\n");
        return -1;
    }

    if (mp3->size < TAG_SIZE || memcmp(mp3->data, "ID3", 3) != 0) {
        fprintf(stderr, "ERROR: ID3v2 tag not found in '%s'\n", filename);
        free(mp3->data);
        memset(mp3, 0, sizeof(*mp3));
        return -1;
    }

    mp3->version_major = mp3->data[3];
    if (mp3->version_major < 2 || mp3->version_major > 4) {
        fprintf(stderr, "ERROR: Unsupported ID3v2 version: 2.%d\n",
                mp3->version_major);
        mp3_free(mp3);
        return -1;
    }

    {
        uint32_t body = syncsafe32(mp3->data + 6);
        if ((uint64_t)body + 10 > mp3->size) {
            fprintf(stderr, "ERROR: Invalid ID3v2 tag size\n");
            mp3_free(mp3);
            return -1;
        }
        mp3->tag_size = (size_t)body + 10;
    }

    return 0;
}

void mp3_free(MP3File *mp3)
{
    free(mp3->data);
    memset(mp3, 0, sizeof(*mp3));
}

static void print_text(const unsigned char *data, size_t n)
{
    size_t i = 0;
    unsigned char enc = 0;

    if (n == 0) {
        printf("(not set)");
        return;
    }

    enc = data[0];
    if (enc == 0) { /* ISO-8859-1 */
        for (i = 1; i < n; ++i) {
            unsigned char c = data[i];
            if (c == 0) break;
            putchar(isprint(c) ? c : '.');
        }
    } else if (enc == 3) { /* UTF-8 */
        for (i = 1; i < n && data[i]; ++i) putchar(data[i]);
    } else if (enc == 1 || enc == 2) {
        /* Keep UTF-16 safe for a terminal without assuming locale. */
        size_t start = 1;
        int little = (enc == 1);
        if (enc == 1 && n >= 3) {
            if (data[1] == 0xff && data[2] == 0xfe) {
                little = 1; start = 3;
            } else if (data[1] == 0xfe && data[2] == 0xff) {
                little = 0; start = 3;
            }
        }
        printf("[UTF-16] ");
        for (i = start; i + 1 < n; i += 2) {
            uint16_t u = little ? (uint16_t)data[i] | ((uint16_t)data[i+1] << 8)
                                : ((uint16_t)data[i] << 8) | data[i+1];
            if (u == 0) break;
            if (u >= 32 && u < 127) putchar((char)u);
            else putchar('?');
        }
    } else {
        printf("[encoding %u] ", enc);
        for (i = 1; i < n && data[i]; ++i) putchar(isprint(data[i]) ? data[i] : '.');
    }
}

static const char *frame_name(const char *id)
{
    if (strcmp(id, "TIT2") == 0 || strcmp(id, "TT2") == 0) return "Title";
    if (strcmp(id, "TPE1") == 0 || strcmp(id, "TP1") == 0) return "Artist";
    if (strcmp(id, "TALB") == 0 || strcmp(id, "TAL") == 0) return "Album";
    if (strcmp(id, "TYER") == 0 || strcmp(id, "TDRC") == 0 || strcmp(id, "TYE") == 0) return "Year";
    if (strcmp(id, "COMM") == 0 || strcmp(id, "COM") == 0) return "Comment";
    if (strcmp(id, "TCON") == 0 || strcmp(id, "TCO") == 0) return "Genre";
    if (strcmp(id, "TRCK") == 0 || strcmp(id, "TRK") == 0) return "Track";
    if (strcmp(id, "TCOM") == 0 || strcmp(id, "TCM") == 0) return "Composer";
    return NULL;
}

static int wanted_frame(const char *id, int version)
{
    (void)version;
    return frame_name(id) != NULL;
}

static void show_frame(const char *label, const unsigned char *p, size_t n)
{
    printf("%-12s: ", label);
    print_text(p, n);
    putchar('\n');
}

int mp3_read_tags(const char *filename)
{
    MP3File mp3;
    size_t pos = 10;
    int version;
    int seen_title = 0, seen_artist = 0, seen_album = 0, seen_year = 0;
    int seen_comment = 0, seen_genre = 0, seen_track = 0, seen_composer = 0;

    if (mp3_load(filename, &mp3) != 0) return -1;
    version = mp3.version_major;

    printf("------------------------------------------------------------\n");
    printf("MP3 Tag Reader and Editor for ID3v2\n");
    printf("------------------------------------------------------------\n");

    while (pos + (version == 2 ? 6 : 10) <= mp3.tag_size) {
        char id[5] = {0};
        uint32_t size;
        size_t header = (version == 2 ? 6 : 10);
        const unsigned char *frame_data;

        memcpy(id, mp3.data + pos, version == 2 ? 3 : 4);
        if (id[0] == 0 || !is_frame_id((unsigned char *)id, version == 2 ? 3 : 4))
            break;

        if (version == 2) {
            size = ((uint32_t)mp3.data[pos+3] << 16) |
                   ((uint32_t)mp3.data[pos+4] << 8) | mp3.data[pos+5];
        } else if (version == 4) {
            size = syncsafe32(mp3.data + pos + 4);
        } else {
            size = be32(mp3.data + pos + 4);
        }

        if ((uint64_t)pos + header + size > mp3.tag_size) break;
        frame_data = mp3.data + pos + header;

        if (wanted_frame(id, version)) {
            const char *name = frame_name(id);
            if (strcmp(name, "Title") == 0 && !seen_title) {
                show_frame("Title", frame_data, size); seen_title = 1;
            } else if (strcmp(name, "Artist") == 0 && !seen_artist) {
                show_frame("Artist", frame_data, size); seen_artist = 1;
            } else if (strcmp(name, "Album") == 0 && !seen_album) {
                show_frame("Album", frame_data, size); seen_album = 1;
            } else if (strcmp(name, "Year") == 0 && !seen_year) {
                show_frame("Year", frame_data, size); seen_year = 1;
            } else if (strcmp(name, "Comment") == 0 && !seen_comment) {
                show_frame("Comment", frame_data, size); seen_comment = 1;
            } else if (strcmp(name, "Genre") == 0 && !seen_genre) {
                show_frame("Genre", frame_data, size); seen_genre = 1;
            } else if (strcmp(name, "Track") == 0 && !seen_track) {
                show_frame("Track", frame_data, size); seen_track = 1;
            } else if (strcmp(name, "Composer") == 0 && !seen_composer) {
                show_frame("Composer", frame_data, size); seen_composer = 1;
            }
        }
        pos += header + size;
    }

    if (!seen_title)   printf("%-12s: (not set)\n", "Title");
    if (!seen_artist)  printf("%-12s: (not set)\n", "Artist");
    if (!seen_album)   printf("%-12s: (not set)\n", "Album");
    if (!seen_year)    printf("%-12s: (not set)\n", "Year");
    if (!seen_comment) printf("%-12s: (not set)\n", "Comment");
    if (!seen_genre)   printf("%-12s: (not set)\n", "Genre");
    if (!seen_track)   printf("%-12s: (not set)\n", "Track");
    if (!seen_composer)printf("%-12s: (not set)\n", "Composer");

    printf("------------------------------------------------------------\n");
    mp3_free(&mp3);
    return 0;
}

static const char *option_frame(char opt, int version)
{
    if (version == 2) {
        switch (opt) {
            case 't': return "TT2";
            case 'T': return "TRK";
            case 'a': return "TP1";
            case 'A': return "TAL";
            case 'y': return "TYE";
            case 'c': return "COM";
            case 'g': return "TCO";
        }
    } else {
        switch (opt) {
            case 't': return "TIT2";
            case 'T': return "TRCK";
            case 'a': return "TPE1";
            case 'A': return "TALB";
            case 'y': return "TYER";
            case 'c': return "COMM";
            case 'g': return "TCON";
        }
    }
    return NULL;
}

static int make_text_frame(unsigned char **out, size_t *out_size,
                           const char *frame_id, const char *value, int version)
{
    size_t len = strlen(value);
    size_t payload = len + 1;
    size_t header = (version == 2 ? 6 : 10);
    size_t total = header + payload;
    unsigned char *p = (unsigned char *)calloc(total, 1);
    if (!p) return -1;

    memcpy(p, frame_id, version == 2 ? 3 : 4);
    if (version == 2) {
        p[3] = (unsigned char)((payload >> 16) & 0xff);
        p[4] = (unsigned char)((payload >> 8) & 0xff);
        p[5] = (unsigned char)(payload & 0xff);
    } else if (version == 4) {
        put_syncsafe(p + 4, (uint32_t)payload);
    } else {
        put_be32(p + 4, (uint32_t)payload);
    }
    p[header] = 3; /* UTF-8 */
    memcpy(p + header + 1, value, len);

    *out = p;
    *out_size = total;
    return 0;
}

static int find_frame(const MP3File *mp3, const char *wanted,
                      size_t *frame_pos, size_t *frame_total)
{
    size_t pos = 10;
    int version = mp3->version_major;

    while (pos + (version == 2 ? 6 : 10) <= mp3->tag_size) {
        char id[5] = {0};
        size_t header = version == 2 ? 6 : 10;
        uint32_t size;

        memcpy(id, mp3->data + pos, version == 2 ? 3 : 4);
        if (id[0] == 0 || !is_frame_id((unsigned char *)id, version == 2 ? 3 : 4))
            break;

        if (version == 2)
            size = ((uint32_t)mp3->data[pos+3] << 16) |
                   ((uint32_t)mp3->data[pos+4] << 8) | mp3->data[pos+5];
        else if (version == 4)
            size = syncsafe32(mp3->data + pos + 4);
        else
            size = be32(mp3->data + pos + 4);

        if ((uint64_t)pos + header + size > mp3->tag_size) break;

        if (strncmp(id, wanted, version == 2 ? 3 : 4) == 0) {
            *frame_pos = pos;
            *frame_total = header + size;
            return 0;
        }
        pos += header + size;
    }
    return -1;
}

static int write_file(const char *filename, const unsigned char *data, size_t size)
{
    char tmp[4096];
    FILE *fp;
    size_t written;

    if (snprintf(tmp, sizeof(tmp), "%s.tmp", filename) >= (int)sizeof(tmp)) {
        fprintf(stderr, "ERROR: File path too long\n");
        return -1;
    }

    fp = fopen(tmp, "wb");
    if (!fp) {
        fprintf(stderr, "ERROR: Cannot create temporary file '%s': %s\n",
                tmp, strerror(errno));
        return -1;
    }
    written = fwrite(data, 1, size, fp);
    if (fclose(fp) != 0 || written != size) {
        remove(tmp);
        fprintf(stderr, "ERROR: Failed writing MP3 file\n");
        return -1;
    }

    if (rename(tmp, filename) != 0) {
        remove(tmp);
        fprintf(stderr, "ERROR: Could not replace original file: %s\n", strerror(errno));
        return -1;
    }
    return 0;
}

int mp3_edit_tag(const char *filename, char option, const char *value)
{
    MP3File mp3;
    const char *wanted;
    unsigned char *new_frame = NULL;
    size_t new_frame_size = 0, pos, old_total;
    size_t old_tag_body, new_tag_body, new_tag_size, audio_size;
    unsigned char *out;

    if (mp3_load(filename, &mp3) != 0) return -1;

    wanted = option_frame(option, mp3.version_major);
    if (!wanted) {
        mp3_free(&mp3);
        return -1;
    }

    if (make_text_frame(&new_frame, &new_frame_size, wanted, value,
                        mp3.version_major) != 0) {
        fprintf(stderr, "ERROR: Memory allocation failed\n");
        mp3_free(&mp3);
        return -1;
    }

    if (find_frame(&mp3, wanted, &pos, &old_total) == 0) {
        new_tag_body = (mp3.tag_size - 10) - old_total + new_frame_size;
        new_tag_size = new_tag_body + 10;
        audio_size = mp3.size - mp3.tag_size;

        out = (unsigned char *)malloc(new_tag_size + audio_size);
        if (!out) {
            fprintf(stderr, "ERROR: Memory allocation failed\n");
            free(new_frame);
            mp3_free(&mp3);
            return -1;
        }

        memcpy(out, mp3.data, pos);
        memcpy(out + pos, new_frame, new_frame_size);
        memcpy(out + pos + new_frame_size,
               mp3.data + pos + old_total,
               mp3.tag_size - (pos + old_total));
        memcpy(out + new_tag_size, mp3.data + mp3.tag_size, audio_size);
    } else {
        size_t insert_pos = 10;
        size_t header = (mp3.version_major == 2) ? 6 : 10;
        size_t tag_end = mp3.tag_size;

        /* Insert before padding, so the new frame is visible to the reader. */
        while (insert_pos + header <= tag_end) {
            char id[5] = {0};
            uint32_t fsize;

            memcpy(id, mp3.data + insert_pos,
                   mp3.version_major == 2 ? 3 : 4);
            if (id[0] == 0 ||
                !is_frame_id((unsigned char *)id,
                             mp3.version_major == 2 ? 3 : 4))
                break;

            if (mp3.version_major == 2)
                fsize = ((uint32_t)mp3.data[insert_pos+3] << 16) |
                        ((uint32_t)mp3.data[insert_pos+4] << 8) |
                        mp3.data[insert_pos+5];
            else if (mp3.version_major == 4)
                fsize = syncsafe32(mp3.data + insert_pos + 4);
            else
                fsize = be32(mp3.data + insert_pos + 4);

            if ((uint64_t)insert_pos + header + fsize > tag_end)
                break;
            insert_pos += header + fsize;
        }

        old_tag_body = mp3.tag_size - 10;
        new_tag_body = old_tag_body + new_frame_size;
        new_tag_size = new_tag_body + 10;
        audio_size = mp3.size - mp3.tag_size;

        out = (unsigned char *)malloc(new_tag_size + audio_size);
        if (!out) {
            fprintf(stderr, "ERROR: Memory allocation failed\n");
            free(new_frame);
            mp3_free(&mp3);
            return -1;
        }

        memcpy(out, mp3.data, insert_pos);
        memcpy(out + insert_pos, new_frame, new_frame_size);
        memcpy(out + insert_pos + new_frame_size,
               mp3.data + insert_pos,
               mp3.tag_size - insert_pos);
        memcpy(out + new_tag_size, mp3.data + mp3.tag_size, audio_size);
    }

    /* Preserve ID3 header and update its size. */
    if (mp3.version_major == 4)
        put_syncsafe(out + 6, (uint32_t)(new_tag_size - 10));
    else
        put_syncsafe(out + 6, (uint32_t)(new_tag_size - 10));

    if (write_file(filename, out, new_tag_size + audio_size) != 0) {
        free(out);
        free(new_frame);
        mp3_free(&mp3);
        return -1;
    }

    printf("---------------- SELECTED EDIT DETAILS ----------------\n");
    printf("Tag          : %s\n", wanted);
    printf("New value    : %s\n", value);
    printf("File         : %s\n", filename);
    printf("---------------------------------------------------------\n");
    printf("%s changed successfully\n", frame_name(wanted));

    free(out);
    free(new_frame);
    mp3_free(&mp3);
    return 0;
}

void print_help(const char *program)
{
    printf("MP3 Tag Reader & Editor\n\n");
    printf("Usage:\n");
    printf("  %s -v mp3filename\n", program);
    printf("  %s -e -t \"value\" mp3filename   (Title)\n", program);
    printf("  %s -e -T \"value\" mp3filename   (Track)\n", program);
    printf("  %s -e -a \"value\" mp3filename   (Artist)\n", program);
    printf("  %s -e -A \"value\" mp3filename   (Album)\n", program);
    printf("  %s -e -y \"value\" mp3filename   (Year)\n", program);
    printf("  %s -e -c \"value\" mp3filename   (Comment)\n", program);
    printf("  %s -e -g \"value\" mp3filename   (Genre)\n", program);
    printf("  %s -h\n", program);
    printf("  %s --version\n", program);
    printf("\nOptions:\n");
    printf("  -v  View/read ID3v2 tag information\n");
    printf("  -e  Edit a selected tag\n");
    printf("  -t  Modify Title\n");
    printf("  -T  Modify Track\n");
    printf("  -a  Modify Artist\n");
    printf("  -A  Modify Album\n");
    printf("  -y  Modify Year\n");
    printf("  -c  Modify Comment\n");
    printf("  -g  Modify Genre\n");
    printf("  -h  Display help information\n");
}

void print_version(void)
{
    printf("MP3 Tag Reader & Editor version 1.0\n");
    printf("ID3v2.2 / ID3v2.3 / ID3v2.4 reader; ID3v2 editor\n");
}
