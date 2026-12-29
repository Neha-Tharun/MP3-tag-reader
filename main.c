#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#define FRAME_COUNT 6

void print_help(void);
int check_mp3(char *filename);
int view_mp3(char *filename);
int edit_mp3(char *filename, char *option, char *new_data);

int convert_size(unsigned char *buffer)
{
    int size;

    size = ((int)buffer[0] << 24) |
           ((int)buffer[1] << 16) |
           ((int)buffer[2] << 8) |
           buffer[3];

    return size;
}

void convert_to_big_endian(int size, unsigned char *buffer)
{
    buffer[0] = (size >> 24) & 0xFF;
    buffer[1] = (size >> 16) & 0xFF;
    buffer[2] = (size >> 8) & 0xFF;
    buffer[3] = size & 0xFF;
}

int main(int argc, char *argv[])
{
    if (argc < 2)
    {
        printf("ERROR: Please pass command line arguments\n");
        printf("Use --help for more information\n");
        return -1;
    }

    /* HELP */
    if (strcmp(argv[1], "--help") == 0)
    {
        if (argc != 2)
        {
            printf("ERROR: Invalid arguments for --help\n");
            return -1;
        }

        print_help();
    }

    /* VIEW */
    else if (strcmp(argv[1], "-v") == 0)
    {
        if (argc != 3)
        {
            printf("ERROR: Invalid arguments for -v\n");
            printf("Usage: ./a.out -v <file.mp3>\n");
            return -1;
        }

        if (check_mp3(argv[2]) == 0)
        {
            printf("ERROR: File should have .mp3 extension\n");
            return -1;
        }

        if (view_mp3(argv[2]) != 0)
        {
            return -1;
        }
    }

    /* EDIT */
    else if (strcmp(argv[1], "-e") == 0)
    {
        if (argc != 5)
        {
            printf("ERROR: Invalid arguments for -e\n");
            printf("Usage: ./a.out -e <option> <data> <file.mp3>\n");
            return -1;
        }

        if (check_mp3(argv[4]) == 0)
        {
            printf("ERROR: File should have .mp3 extension\n");
            return -1;
        }

        if (strcmp(argv[2], "-t") == 0 ||
            strcmp(argv[2], "-a") == 0 ||
            strcmp(argv[2], "-A") == 0 ||
            strcmp(argv[2], "-y") == 0 ||
            strcmp(argv[2], "-m") == 0 ||
            strcmp(argv[2], "-c") == 0)
        {
            if (edit_mp3(argv[4], argv[2], argv[3]) != 0)
            {
                return -1;
            }
        }
        else
        {
            printf("ERROR: Invalid edit option %s\n", argv[2]);
            printf("Use --help for more information\n");
            return -1;
        }
    }

    else
    {
        printf("ERROR: Invalid option %s\n", argv[1]);
        printf("Use --help for more information\n");
        return -1;
    }

    return 0;
}

/* HELP */
void print_help(void)
{
    printf("\n");
    printf("------------------------------------------\n");
    printf("       MP3 TAG READER AND EDITOR\n");
    printf("------------------------------------------\n");

    printf("\nVIEW OPERATION:\n");
    printf("./a.out -v <file.mp3>\n");

    printf("\nEDIT OPERATION:\n");
    printf("./a.out -e -t <new_title> <file.mp3>\n");
    printf("./a.out -e -a <new_artist> <file.mp3>\n");
    printf("./a.out -e -A <new_album> <file.mp3>\n");
    printf("./a.out -e -y <new_year> <file.mp3>\n");
    printf("./a.out -e -m <new_content> <file.mp3>\n");
    printf("./a.out -e -c <new_comment> <file.mp3>\n");

    printf("\n------------------------------------------\n");
}

/* CHECK MP3 */
int check_mp3(char *filename)
{
    int len;

    len = strlen(filename);

    if (len < 4)
    {
        return 0;
    }

    if (strcmp(filename + len - 4, ".mp3") == 0)
    {
        return 1;
    }

    return 0;
}

/* VIEW */
int view_mp3(char *filename)
{
    FILE *fp;
    char buffer[4];

    fp = fopen(filename, "rb");

    if (fp == NULL)
    {
        printf("ERROR: Unable to open file %s\n", filename);
        return -1;
    }

    printf("MP3 file opened successfully\n");

    if (fread(buffer, 1, 3, fp) != 3)
    {
        printf("ERROR: Unable to read ID3 header\n");
        fclose(fp);
        return -1;
    }

    buffer[3] = '\0';

    if (strcmp(buffer, "ID3") != 0)
    {
        printf("ERROR: This is not an ID3 MP3 file\n");
        fclose(fp);
        return -1;
    }

    printf("ID3 Header found\n");

    /* Skip version, flags and tag size */
    fseek(fp, 7, SEEK_CUR);

    for (int i = 0; i < FRAME_COUNT; i++)
    {
        char tag[5];
        unsigned char size_buffer[4];
        unsigned char flags[2];
        int size;
        char *content;

        if (fread(tag, 1, 4, fp) != 4)
        {
            break;
        }

        tag[4] = '\0';

        if (fread(size_buffer, 1, 4, fp) != 4)
        {
            break;
        }

        size = convert_size(size_buffer);

        if (size <= 0 || size > 1000000)
        {
            printf("ERROR: Invalid frame size\n");
            fclose(fp);
            return -1;
        }

        if (fread(flags, 1, 2, fp) != 2)
        {
            break;
        }

        content = malloc(size + 1);

        if (content == NULL)
        {
            printf("ERROR: Memory allocation failed\n");
            fclose(fp);
            return -1;
        }

        if (fread(content, 1, size, fp) != (size_t)size)
        {
            free(content);
            break;
        }

        content[size] = '\0';

        printf("\nTag: %s\n", tag);
        printf("Size: %d\n", size);
        printf("Flags: %02X %02X\n", flags[0], flags[1]);

        if (size > 1)
        {
            printf("Content: %s\n", content + 1);

            if (strcmp(tag, "TIT2") == 0)
            {
                printf("Title      : %s\n", content + 1);
            }
            else if (strcmp(tag, "TPE1") == 0)
            {
                printf("Artist     : %s\n", content + 1);
            }
            else if (strcmp(tag, "TALB") == 0)
            {
                printf("Album      : %s\n", content + 1);
            }
            else if (strcmp(tag, "TYER") == 0)
            {
                printf("Year       : %s\n", content + 1);
            }
            else if (strcmp(tag, "TCON") == 0)
            {
                printf("Content    : %s\n", content + 1);
            }
            else if (strcmp(tag, "TCOM") == 0)
            {
                printf("Composer   : %s\n", content + 1);
            }
        }

        free(content);
    }

    fclose(fp);

    return 0;
}

/* EDIT */
int edit_mp3(char *filename, char *option, char *new_data)
{
    FILE *fp;
    FILE *new_fp;

    char buffer[4];
    char header[10];
    char tag[5];

    unsigned char size_buffer[4];
    unsigned char flags[2];
    unsigned char new_size_buffer[4];

    int size;
    int new_size;
    int edit_frame;

    char *content;
    char *new_content;

    fp = fopen(filename, "rb");

    if (fp == NULL)
    {
        printf("ERROR: Unable to open file %s\n", filename);
        return -1;
    }

    /* Check ID3 */
    if (fread(buffer, 1, 3, fp) != 3)
    {
        printf("ERROR: Unable to read ID3 header\n");
        fclose(fp);
        return -1;
    }

    buffer[3] = '\0';

    if (strcmp(buffer, "ID3") != 0)
    {
        printf("ERROR: This is not an ID3 MP3 file\n");
        fclose(fp);
        return -1;
    }

    printf("ID3 Header found\n");

    /* Read complete header */
    fseek(fp, 0, SEEK_SET);

    if (fread(header, 1, 10, fp) != 10)
    {
        printf("ERROR: Unable to read ID3 header\n");
        fclose(fp);
        return -1;
    }

    new_fp = fopen("mp3/duplicate.mp3", "wb");

    if (new_fp == NULL)
    {
        printf("ERROR: Unable to create duplicate file\n");
        fclose(fp);
        return -1;
    }

    /* Copy header */
    fwrite(header, 1, 10, new_fp);

    /* Process all frames */
    for (int i = 0; i < FRAME_COUNT; i++)
    {
        if (fread(tag, 1, 4, fp) != 4)
        {
            break;
        }

        tag[4] = '\0';

        if (fread(size_buffer, 1, 4, fp) != 4)
        {
            break;
        }

        size = convert_size(size_buffer);

        if (size <= 0 || size > 1000000)
        {
            printf("ERROR: Invalid frame size\n");
            fclose(fp);
            fclose(new_fp);
            return -1;
        }

        if (fread(flags, 1, 2, fp) != 2)
        {
            break;
        }

        content = malloc(size + 1);

        if (content == NULL)
        {
            printf("ERROR: Memory allocation failed\n");
            fclose(fp);
            fclose(new_fp);
            return -1;
        }

        if (fread(content, 1, size, fp) != (size_t)size)
        {
            free(content);
            break;
        }

        content[size] = '\0';

        edit_frame = 0;

        /* Identify frame to edit */
        if (strcmp(option, "-t") == 0 &&
            strcmp(tag, "TIT2") == 0)
        {
            edit_frame = 1;
        }
        else if (strcmp(option, "-a") == 0 &&
                 strcmp(tag, "TPE1") == 0)
        {
            edit_frame = 1;
        }
        else if (strcmp(option, "-A") == 0 &&
                 strcmp(tag, "TALB") == 0)
        {
            edit_frame = 1;
        }
        else if (strcmp(option, "-y") == 0 &&
                 strcmp(tag, "TYER") == 0)
        {
            edit_frame = 1;
        }
        else if (strcmp(option, "-m") == 0 &&
                 strcmp(tag, "TCON") == 0)
        {
            edit_frame = 1;
        }
        else if (strcmp(option, "-c") == 0 &&
                 strcmp(tag, "TCOM") == 0)
        {
            edit_frame = 1;
        }

        if (edit_frame)
        {
            printf("Old Data: %s\n", content + 1);

            new_size = strlen(new_data) + 1;

            new_content = malloc(new_size);

            if (new_content == NULL)
            {
                printf("ERROR: Memory allocation failed\n");
                free(content);
                fclose(fp);
                fclose(new_fp);
                return -1;
            }

            /* Encoding byte */
            new_content[0] = 0;

            /* New data */
            strcpy(new_content + 1, new_data);

            /* Convert size */
            convert_to_big_endian(new_size, new_size_buffer);

            /* Write modified frame */
            fwrite(tag, 1, 4, new_fp);
            fwrite(new_size_buffer, 1, 4, new_fp);
            fwrite(flags, 1, 2, new_fp);
            fwrite(new_content, 1, new_size, new_fp);

            printf("New Data written\n");

            free(new_content);
        }
        else
        {
            /* Write unchanged frame */
            fwrite(tag, 1, 4, new_fp);
            fwrite(size_buffer, 1, 4, new_fp);
            fwrite(flags, 1, 2, new_fp);
            fwrite(content, 1, size, new_fp);
        }

        free(content);
    }

    fclose(fp);
    fclose(new_fp);

    printf("Edit operation completed\n");

    return 0;
}