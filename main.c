#include <stdio.h>
#include <string.h>
#include "mp3tag.h"

int main(int argc, char *argv[])
{
    if (argc == 2 && strcmp(argv[1], "-h") == 0) {
        print_help(argv[0]);
        return 0;
    }

    if (argc == 2 && strcmp(argv[1], "--help") == 0) {
        print_help(argv[0]);
        return 0;
    }

    if (argc == 2 && strcmp(argv[1], "--version") == 0) {
        print_version();
        return 0;
    }

    /* PDF reference uses: ./a.out -v song.mp3 for viewing */
    if (argc == 3 && strcmp(argv[1], "-v") == 0) {
        return mp3_read_tags(argv[2]) == 0 ? 0 : 1;
    }

    /* Editing: ./a.out -e -t/-T/-a/-A/-y/-c/-g value song.mp3 */
    if (argc == 5 && strcmp(argv[1], "-e") == 0) {
        const char *opt = argv[2];
        if (opt[0] != '-' || opt[1] == '\0' || opt[2] != '\0') {
            fprintf(stderr, "ERROR: INVALID EDIT OPTION\n");
            print_help(argv[0]);
            return 1;
        }

        switch (opt[1]) {
            case 't': case 'T': case 'a': case 'A':
            case 'y': case 'c': case 'g':
                return mp3_edit_tag(argv[4], opt[1], argv[3]) == 0 ? 0 : 1;
            default:
                fprintf(stderr, "ERROR: INVALID EDIT OPTION\n");
                print_help(argv[0]);
                return 1;
        }
    }

    fprintf(stderr, "ERROR: %s : INVALID ARGUMENTS\n\n", argv[0]);
    print_help(argv[0]);
    return 1;
}
