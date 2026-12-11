#include <stdio.h>
#include <string.h>
#include "view.h"

// Function to check ID3
int check_id3_tag(FILE *fp)
{
    char header[10];

    rewind(fp);

    if (fread(header, 1, 10, fp) != 10)
        return 0;

    if (strncmp(header, "ID3", 3) != 0)
        return 0;

    return 1;
}

// Function to check version
int check_version(FILE *fp)
{
    unsigned char version;

    if (fseek(fp, 3, SEEK_SET) != 0)
        return 0;

    if (fread(&version, 1, 1, fp) != 1)
        return 0;

    if (version != 3)
        return 0;

    return 1;
}

// Function to get the tag size
unsigned int get_tag_size(FILE *fp)
{
    unsigned char size_bytes[4];

    if (fseek(fp, 6, SEEK_SET) != 0)
        return 0;

    if (fread(size_bytes, 1, 4, fp) != 4)
        return 0;

    // Each byte uses only 7 bits in a synchsafe integer
    if ((size_bytes[0] | size_bytes[1] |
         size_bytes[2] | size_bytes[3]) & 0x80)
        return 0;

    return ((unsigned int)size_bytes[0] << 21) |
           ((unsigned int)size_bytes[1] << 14) |
           ((unsigned int)size_bytes[2] << 7) |
           (unsigned int)size_bytes[3];
}

// Function to view MP3 file
int view_tags(char *filename)
{
    FILE *fp;
    char frame_id[5]; // stores frame ID(4 bytes) ie. TIT2,TPE1
    unsigned char size_bytes[4]; //stores four bytes for frame size
    unsigned int tag_size, size;
    unsigned int pos = 0; // Tracks ho many bytes of data have been processed
    char data[100];  // temporarily stores the data read from the frame(like a buffer)
    char *label; //points to display label ie,TITLE

    // Open file in read mode
    fp = fopen(filename, "rb");

    if (fp == NULL)
    {
        printf("Error: Cannot open file\n");
        return 1;
    }

    printf("File opened successfully\n");

    // Check ID3 tag
    if (check_id3_tag(fp) == 0)
    {
        printf("Error reading ID3 header\n");
        fclose(fp);
        return 1;
    }

    // Check ID3 version
    if (check_version(fp) == 0)
    {
        printf("Unsupported ID3 version\n");
        fclose(fp);
        return 1;
    }

    printf("Valid ID3v2.3 tag found\n");

    tag_size = get_tag_size(fp);

    if (tag_size == 0)
    {
        printf("Invalid or empty ID3 tag size\n");
        fclose(fp);
        return 1;
    }

    // Skip the 10-byte ID3 header
    if (fseek(fp, 10, SEEK_SET) != 0)
    {
        printf("Error seeking in file\n");
        fclose(fp);
        return 1;
    }

    printf("\n                   MP3 TAG INFORMATION                   \n\n");

    // Go through the frames
    //pos + 10 ? => skipping the =header
    //tag_size => whole size of all tags ie. TITLE:believer ....
    while (pos + 10 <= tag_size)
    {
        // Read frame ID
        //4 => ex.TIT2,TPE1 ...
        if (fread(frame_id, 1, 4, fp) != 4)
            break;

        if (frame_id[0] == 0)
            break;

        frame_id[4] = '\0';

        // Read frame size
        //suppose next four bytes are 00 00 00 0C =>12(but 12 will be in big-endian)
        //so convert then into integer
        if (fread(size_bytes, 1, 4, fp) != 4)
            break;

        // Convert 4 big-endian bytes into an integer
        size = ((unsigned int)size_bytes[0] << 24) |
               ((unsigned int)size_bytes[1] << 16) |
               ((unsigned int)size_bytes[2] << 8) |
               (unsigned int)size_bytes[3];

        // Check whether the frame fits within the tag
        // if (size == 0 || size > tag_size - pos - 10U)
        // {
        //     printf("Invalid frame size\n");
        //     fclose(fp);
        //     return 1;
        // }

        // Read the 2 frame-flag bytes
        // FRAME ID = 4 bytes
        //FRAME SIZE = 4 bytes
        //FRAME FLAGES = 2 bytes = 10 bytes 
        //then frame data
        if (fseek(fp, 2, SEEK_CUR) != 0)
        {
            fclose(fp);
            return 1;
        }

        // Select the frames we need
        label = NULL;

        if (strcmp(frame_id, "TIT2") == 0)
            label = " TITLE     : ";
        else if (strcmp(frame_id, "TPE1") == 0)
            label = " ARTIST    : ";
        else if (strcmp(frame_id, "TALB") == 0)
            label = " ALBUM     : ";
        else if (strcmp(frame_id, "TYER") == 0)
            label = " YEAR      : ";
        else if (strcmp(frame_id, "TCON") == 0)
            label = " GENRE     : ";
        else if (strcmp(frame_id, "COMM") == 0)
            label = " COMMENT   : ";

            //executes when no label is selected
            // ex : TSSE 
        if (label == NULL)
        {
            // Skip data for an unselected frame
            if (fseek(fp, (long)size, SEEK_CUR) != 0)
            {
                fclose(fp);
                return 1;
            }
        }
        else
        {
            // Read  the selected frame data
            int len = size;

            //char data[100];
            //so sizeof(data)==100
            if (len > sizeof(data))
                len = sizeof(data);

            //If the frame is larger than the buffer, 
            //the program limits the read to 100 bytes to avoid writing beyond the buffer.
                //after that read data from fp to data
            if (fread(data, 1, len, fp) != len)
            {
                printf("Error reading frame data\n");
                fclose(fp);
                return 1;
            }

            // Skip any remaining frame data
            if (size > len)
            {
                if (fseek(fp, (long)(size - len), SEEK_CUR) != 0)
                {
                    fclose(fp);
                    return 1;
                }
            }

            //like TITLE : 
            printf("%s", label);

            // Display ordinary text frames
            if (strcmp(frame_id, "COMM") != 0)
            {
                //  1? => Skipping the text-encoding byte
                for (int i = 1; i < len; i++)
                {
                //It prints only bytes in the range of printable basic ASCII characters.
                    if (data[i] >= 32 && data[i] <= 126)
                        printf("%c", data[i]);
                }
            }
            else
            {
                //executes when frame-id will be COMM
                //comm has ann encodin byte
                //comm has 3-byte language field
                //description & comment text
                // Basic handling for a comment frame
                if (len >= 4)
                {
                 //4 ? =>skipping the encoding byte and language field 
                    for (int i = 4; i < len; i++)
                    {
                        if (data[i] >= 32 && data[i] <= 126)
                            printf("%c", data[i]);
                    }
                }
            }

            printf("\n");
        }

        //suppose pos = 0 && size =12
        // so 0 + 0 +12 = 22
        //pos = 22; (for TIT2 => header = 10 + frame data=> 10 =22); audio data not included
        //means 22 bytes of ID3 tag data have been processed &
        // it is ready to process another frame
        pos += 10 + size;
    }

    printf("\n-----------------------------------------------------------\n");

    fclose(fp);
    return 0;
}

