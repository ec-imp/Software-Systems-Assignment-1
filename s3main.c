#include "s3.h"

char *s3_path; 

int main(int argc, char *argv[]){

    ///Stores the command line input
    char line[MAX_LINE];

    /// The last (previous) working directory
    char lwd[MAX_PROMPT_LEN - 6];

    if ((s3_path = realpath(argv[0], NULL)) == NULL){
        perror("realpath");
        return 1;
    }

    init_lwd(lwd); /// Implement this function: initializes lwd with the cwd (using getcwd)

    if (argc == 3 && strcmp(argv[1], "-c") == 0) {
        if (strlen(argv[2]) >= sizeof(line)) {
            fprintf(stderr, "Command too long\n");
            return 1;
        }

        batch_execute(argv[2], lwd);
        return 0;
    }

    while (1) {
        read_command_line(line); //save the command line as one long string in line

        batch_execute(line, lwd);
    }

    return 0;
    
}
