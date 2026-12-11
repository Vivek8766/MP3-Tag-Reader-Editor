#ifndef VIEW_H
#define VIEW_H

#include <stdio.h>

// Check ID3 header
int check_id3_tag(FILE *fp);

// Check ID3 version
int check_version(FILE *fp);

// Get overall ID3 tag size
unsigned int get_tag_size(FILE *fp);

// View MP3 tags
int view_tags(char *filename);

#endif

