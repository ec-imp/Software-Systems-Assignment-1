#include "s3.h"

//path of s3 and command_history.txt, must be place in the same directory
char *s3_path; 
char history_path[MAX_LINE];

int main(int argc, char *argv[]){

    ///Stores the command line input in variable line as a long string.
    char line[MAX_LINE];

    /// The last (previous) working directory
    char lwd[MAX_PROMPT_LEN - 6];

    //get the path of the executable s3
    if ((s3_path = realpath(argv[0], NULL)) == NULL){
        perror("realpath");
        return 1;
    }

    init_lwd(lwd); //set the previous directory to the starting directory

    //copy the path of s3, replace "s3" with "command_history.txt" and save it in history_path
    if (strlen(s3_path) - 2 + 19 > sizeof(history_path) - 1){
        fprintf(stderr, "file path too long\n");
        return 1;
    }
    strcpy(history_path, s3_path);
    strcpy(history_path + (strlen(s3_path) - 2), "command_history.txt");

    //to run a command and return to the normal terminal with "-c"
    if (argc == 3 && strcmp(argv[1], "-c") == 0) {
        if (strlen(argv[2]) >= sizeof(line)) {
            fprintf(stderr, "Command too long\n");
            return 1;
        }
        return batch_execute(argv[2], lwd);
    }

    //clear/reset the command history file on restart, won't be reached by subshells,
    //create the file if it is missing
    FILE *command_history = fopen(history_path, "w");
    if (command_history == NULL){
        perror("command_history.txt");
        return 1;
    }
    fclose(command_history);

    //regular sessions
    while (1){
        read_command_line(line); 

        batch_execute(line, lwd);
    }

    return 0;
    
}
