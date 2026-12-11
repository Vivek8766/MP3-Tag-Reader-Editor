#include <stdio.h>
#include <string.h>
#include "view.h"
#include "edit.h"

//........get frame ID
//char * returns the pointer to charecter
char *get_frame_id(char *option){

if(strcmp(option, "-t") == 0){

    return "TIT2";
}
else if(strcmp(option, "-a") == 0){

    return "TPE1";
}
else if(strcmp(option, "-A") == 0){

    return "TALB";
}
else if(strcmp(option, "-y") == 0){

    return "TYER";
}
else if(strcmp(option, "-m") == 0){

    return "TCON";
}
else if(strcmp(option, "-c") == 0){

    return "COMM";
}

//if user enters -z (which is not the frame ID)
return NULL;

}

//function to print the modified tag
//after modifying , it is used to display the success message
void print_modified_tag(char *tag, char *new_data){

if(strcmp(tag, "TIT2") == 0){

    printf("SUCCESS : TITLE updated successfully\n");
}
else if(strcmp(tag, "TPE1") == 0){

    printf("SUCCESS : ARTIST information updated successfully\n");
}    
else if(strcmp(tag, "TALB") == 0){

    printf("SUCCESS : ALBUM name modified successfully\n");
}
else if(strcmp(tag, "TYER") == 0){

    printf("SUCCESS : YEAR information updated successfully\n");
}
else if(strcmp(tag, "TCON") == 0){

    printf("SUCCESS : CONTENT details modified successfully\n");
}
else if(strcmp(tag, "COMM") == 0){

    printf("SUCCESS : COMMENT field updated successfully\n");
}


printf("NEW INPUT : %s\n", new_data);

}

//function to edit tag
int edit_tag(char *filename, char *option, char *new_data){

FILE *fp;            //original MP# file
FILE *temp;         //Temporary file as temp.mp3
char *frame_id;     // stores frame id returned by get_frame_id()
char header[10];    //ID3 Header
char tag[5];        //used to store frame ID (TIT2 ,TPE1 with null char)
char flags[2];      // 2 bytes of flag
unsigned char size_buf[4];    //stores original frame's size bytes
unsigned new_size_buf[4];     //stores edited frames new size bytes
unsigned tag_size_buf[4];     //updated ID3 tag size
unsigned int tag_size;      //overall ID3 tag size
unsigned int new_tag_size = 0;  //updated tag size after editing
unsigned int size;    //current size being read
unsigned int new_size;//new data size of frame after edited
unsigned int pos = 0;
int found = 0;
int ch;


//it stores the frame ID which user want to edit 
frame_id = get_frame_id(option);       // get frame ID

//executes when user enter wrong entry
if(frame_id == NULL){

    printf("Invalid edit option\n");
    return 1;
}

//open MP3 file in read mode+binary mode
//binar mode ? => because MP3 contains binary data not only readable data
fp = fopen(filename, "rb");

if(fp == NULL){

    printf("Unable to open file\n");
    return 1;
}

//header is of 10 bytes
if(check_id3_tag(fp) < 0){

    printf("Error reading ID3 header\n");
    fclose(fp);
    return 1;
}

// version is v3
if(check_version(fp) == 0){

    printf("Unsupported ID3 version\n");
    fclose(fp);
    return 1;
}

//get_tag_size will give overall size of all frames
// so, that size is stored in int tag_size
tag_size = get_tag_size(fp);            

//open temp.mp3 in write mode
temp = fopen("temp.mp3", "wb");

if(temp == NULL){

    printf("Unable to create temp file\n");
    fclose(fp);
    return 1;
}

//copy the 10 bytes of header
//after reading data offset will be at last so rewind it
rewind(fp);

//checking whether 10 bytes of data is read from fp to header
//checkin whether 10 bytes of data is write from fp to header
if(fread(header, 1, 10, fp) != 10 ||
   fwrite(header, 1, 10, temp) != 10){

    printf("Error reading or writing MP3 header\n");
    fclose(fp);
    fclose(temp);
    remove("temp.mp3");
    return 1;
}

//go through the frames
while(pos < tag_size){

    //read frame ID
    //ex=> TIT2 ,TPE1 etc
    if(fread(tag, 1, 4, fp) != 4)
        break;

    //If the first byte read into tag is zero (ex 00 00 00 00 ...)
    //your program assumes there are no more frames and exits the loop.
    //This check prevents the program from treating padding as a real frame ID.
    if(tag[0] == 0)                     
        break;

    tag[4] = '\0';

    //read frame size
    //here if user reads the data ,so it will be in big endian

    if(fread(size_buf, 1, 4, fp) != 4)
        break;
    
    //size_buf contains four individual bytes as size_buf[4]
    // We need to convert them into one integer.
    //convert from big endian
    size = ((unsigned int)size_buf[0] << 24) |
           ((unsigned int)size_buf[1] << 16) |
           ((unsigned int)size_buf[2] << 8) |
           (unsigned int)size_buf[3];

    if(size == 0 || size > tag_size - pos - 10){

        printf("Invalid frame size %u\n", size);
        fclose(fp);
        fclose(temp);
        remove("temp.mp3");
        return 1;
    }

    //read 2 bytes frame flags
    if(fread(flags, 1, 2, fp) != 2){

        printf("Error reading frame flags\n");
        fclose(fp);
        fclose(temp);
        remove("temp.mp3");
        return 1;
    }

    //required frame found
    //checking whether the current frame user want to edit 
    if(strcmp(tag, frame_id) == 0){

        //calculate new frame size
        //suppose new_data = hello =5
        //so,new_size=5+1 (1byte for encoding)
        new_size = strlen(new_data) + 1;

        //convert to big endian
        new_size_buf[0] = (new_size >> 24) & 0xFF;
        new_size_buf[1] = (new_size >> 16) & 0xFF;
        new_size_buf[2] = (new_size >> 8) & 0xFF;
        new_size_buf[3] = new_size & 0xFF;
        //now user has found the frame that user want to edit

        //write frame ID, new size, flags, encoding byte and new text into temp.mp3
        //note:The frame header occupies 10 bytes, and the frame data occupies 6 bytes.
        if(fwrite(tag, 1, 4, temp) != 4 ||      // write 4-byte frame-ID into temp.mp3 ie.TIT2 or TYER
           fwrite(new_size_buf, 1, 4, temp) != 4 ||   //write new frame size into temp.mp3
           fwrite(flags, 1, 2, temp) != 2 ||    //write flags into temp.mp3
           fputc(0, temp) == EOF ||      // write 1 byte into temp.mp3(text encoding byte)
           fwrite(new_data, 1, strlen(new_data), temp) != strlen(new_data)){

            printf("Error writing updated frame\n");
            fclose(fp);
            fclose(temp);
            remove("temp.mp3");
            return 1;
        }

        //skip old frame data
        //now we have already written the updated frame into temp.mp3
        if(fseek(fp, size, SEEK_CUR) != 0){

            printf("Error skipping old frame data\n");
            fclose(fp);
            fclose(temp);
            remove("temp.mp3");
            return 1;
        }

        //the tag size changed
        new_tag_size = tag_size - size + new_size;
        found = 1;
        break;
    }

    //not our frame: copy it as it is
    //if frame ID matches the frame user want to edit 
    //then it will enter the loop that we have seen upwards
    //now,what if it does not matches , then program reaches here
    if(fwrite(tag, 1, 4, temp) != 4 ||
       fwrite(size_buf, 1, 4, temp) != 4 ||
       fwrite(flags, 1, 2, temp) != 2){

        printf("Error copying frame header\n");
        fclose(fp);
        fclose(temp);
        remove("temp.mp3");
        return 1;
    }

    for(int i = 0; i < size; i++){

        //reading 1 byte at a time till i<size
        ch = fgetc(fp);
        //program unexpectedly reached the end of the original file
        // before reading the required data.
        if(ch == EOF || fputc(ch, temp) == EOF){

            printf("Error copying frame data\n");
            fclose(fp);
            fclose(temp);
            remove("temp.mp3");
            return 1;
        }
    }
    //pos will keep on changing for each frames
    pos = pos + 10 + size;
}

//frame not found
//used when required frame hasn't found
if(found == 0){

    printf("Tag not found in the file\n");
    fclose(fp);
    fclose(temp);
    remove("temp.mp3");
    return 1;
}

//copy remaining MP3 file data
//suppose original mp3 file contains
//[ID3 header]
//[Artist frame]
//[Title frame]
//[Album frame]
//[Audio data]  & user want to edit title frame
//but after that the remaining data will be
//[Album frame]
//[Audio data]
//thus this while loop is used to print remaining data
while((ch = fgetc(fp)) != EOF){ 

    if(fputc(ch, temp) == EOF){

        printf("Error copying remaining file data\n");
        fclose(fp);
        fclose(temp);
        remove("temp.mp3");
        return 1;
    }
}
//executes if any error occours
if(ferror(fp)){

    printf("Error reading remaining file data\n");
    fclose(fp);
    fclose(temp);
    remove("temp.mp3");
    return 1;
}

//write the new tag size in the header (7 bits per byte)
//tag_size is shifted by 7 bits at a time
tag_size_buf[0] = (new_tag_size >> 21) & 0x7F;
tag_size_buf[1] = (new_tag_size >> 14) & 0x7F;
tag_size_buf[2] = (new_tag_size >> 7) & 0x7F;
tag_size_buf[3] = new_tag_size & 0x7F;


//header conatins 
//0-2 => ID3
//3 => version 3
//4-5 => flags
//6-9 => Overall ID3 tag size
if(fseek(temp, 6, SEEK_SET) != 0 ||
   fwrite(tag_size_buf, 1, 4, temp) != 4){  //writing 4 bytes into temp.mp3

    printf("Error updating tag size\n");
    fclose(fp);
    fclose(temp);
    remove("temp.mp3");
    return 1;
}

//close the files
if(fclose(fp) != 0 || fclose(temp) != 0){

    printf("Error closing files\n");
    remove("temp.mp3");
    return 1;
}

//replace the original file only after creating the temporary file
remove(filename);
if(rename("temp.mp3", filename) != 0){

    printf("Unable to replace original file\n");
    remove("temp.mp3");
    return 1;
}

print_modified_tag(frame_id, new_data);

return 0;


}
