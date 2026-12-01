# MP3 Tag Reader & Editor

C project based on the supplied Emertxe **MP3 Tag Reader & Editor** reference.

The reference describes ID3 metadata and ID3v1/ID3v2, and its usage examples use:
- `-v` to view an MP3's tags
- `-e` followed by a tag option to edit metadata
- `-h` / `--help` for usage information

Supported edit options:
- `-t` Title (`TIT2`)
- `-T` Track (`TRCK`)
- `-a` Artist (`TPE1`)
- `-A` Album (`TALB`)
- `-y` Year (`TYER`)
- `-c` Comment (`COMM`)
- `-g` Genre (`TCON`)

## Build in Ubuntu / WSL

```bash
cd mp3_tag_reader_project
make
```

Or:

```bash
gcc -Wall -Wextra -std=c11 -O2 main.c mp3tag.c -o mp3tag
```

## Run

View:

```bash
./mp3tag -v sample.mp3
```

Help:

```bash
./mp3tag -h
```

Edit title:

```bash
./mp3tag -e -t "My Song" sample.mp3
```

Edit artist:

```bash
./mp3tag -e -a "My Artist" sample.mp3
```

Edit album:

```bash
./mp3tag -e -A "My Album" sample.mp3
```

Edit year:

```bash
./mp3tag -e -y "2026" sample.mp3
```

Edit comment:

```bash
./mp3tag -e -c "My Comment" sample.mp3
```

Edit genre:

```bash
./mp3tag -e -g "Rock" sample.mp3
```

Edit track:

```bash
./mp3tag -e -T "01" sample.mp3
```

## Notes

This implementation focuses on ID3v2.2, ID3v2.3 and ID3v2.4 frames. New edited text frames are written as UTF-8 text frames. Always keep a backup of an MP3 before testing an editor.

The PDF's examples contain a small inconsistency: the help screenshot describes `-v` as version information, while the View example uses `-v mp3filename`. This project follows the View example and provides `--version` for version information.
