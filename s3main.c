#include "s3.h"

char *s3_path; 
char history_path[MAX_LINE];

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

    if (strlen(s3_path) - 2 + 19 > sizeof(history_path) - 1){
        fprintf(stderr, "file path too long\n");
        return 1;
    }

    strcpy(history_path, s3_path);
    strcpy(history_path + (strlen(s3_path) - 2), "command_history.txt");

    if (argc == 3 && strcmp(argv[1], "-c") == 0) {
        if (strlen(argv[2]) >= sizeof(line)) {
            fprintf(stderr, "Command too long\n");
            return 1;
        }
        return batch_execute(argv[2], lwd);
    }

    FILE *command_history = fopen(history_path, "w");
    if (command_history == NULL){
        perror("command_history.txt");
        return 1;
    }
    fclose(command_history);

    while (1) {
        read_command_line(line); //one long string

        batch_execute(line, lwd);
    }

    return 0;
    
}
