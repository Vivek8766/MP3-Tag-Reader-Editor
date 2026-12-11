#ifndef EDIT_H
#define EDIT_H

// Edit one tag of the MP3 file
// filename = MP3 file name
// option = tag option (-t, -a, -A, -y, -m, -c)
// new_data = new value for the selected tag
int edit_tag(char *filename, char *option, char *new_data);

#endif
