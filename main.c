#include <stdio.h>
#include <string.h>
#include "view.h"
#include "edit.h"

// Shown when the command line arguments are wrong 
void print_usage()
{
    printf("ERROR: ./a.out : INVALID ARGUMENTS\n");
    printf("USAGE :\n");
    printf("To view please pass like: ./a.out -v mp3filename\n");
    printf("To edit please pass like: ./a.out -e -t/-a/-A/-y/-m/-c changing_text mp3filename\n");
    printf("To get help pass like: ./a.out --help\n");
}

// Shown when the user types ./a.out --help 
void print_help()
{
    printf("\n------------------------HELP MENU----------------------------------\n\n");
    printf("1. -v -> to view mp3 file contents\n");
    printf("2. -e -> to edit mp3 file contents\n");
    printf("\t2.1. -t -> to edit song title\n");
    printf("\t2.2. -a -> to edit artist name\n");
    printf("\t2.3. -A -> to edit album name\n");
    printf("\t2.4. -y -> to edit year\n");
    printf("\t2.5. -m -> to edit content\n");
    printf("\t2.6. -c -> to edit comment\n");
    printf("\n-------------------------------------------------------------------------\n\n");
}

// Returns 1 if the file name ends with .mp3, otherwise returns 0 
int is_mp3_file(char *name)
{
    int len = strlen(name);

    if (len > 4 && strcmp(name + len - 4, ".mp3") == 0){
        return 1;

    }else{

        return 0;
    }
}

int main(int argc, char *argv[])
{
    // No command line arguments 
    if (argc < 2)
    {
        print_usage();
        return 1;
    }

    // Help:  ./a.out --help 
    if (strcmp(argv[1], "--help") == 0)
    {
        print_help();
        return 0;
    }

    //  View:  ./a.out -v sample.mp3 
    if (strcmp(argv[1], "-v") == 0 && argc == 3 && is_mp3_file(argv[2]))
    {
        return view_tags(argv[2]);
    }

    // Edit:  ./a.out -e -t/-a/-A/-y/-m/-c new_value sample.mp3 
    if (strcmp(argv[1], "-e") == 0 && argc == 5 && is_mp3_file(argv[4])
        && strlen(argv[2]) == 2 && argv[2][0] == '-'
        && strchr("taAymc", argv[2][1]) != NULL)
    {
       return edit_tag(argv[4],argv[2],argv[3]);
    }

    // 5. Anything else is wrong 
    print_usage();
    return 1;
}