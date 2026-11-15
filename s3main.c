#include "s3.h"

int main(int argc, char *argv[]){

    ///Stores the command line input
    char line[MAX_LINE];

    ///Stores pointers to command arguments.
    ///The first element of the array is the command name.
    char *args[MAX_ARGS];

    ///Stores the number of arguments
    int argsc;

    while (1) {
        read_command_line(line);

        parse_command(line, args, &argsc);

        if (command_has_pipe(args, argsc) != -1){
            launch_with_pipes(args, argsc);
        }
        else {
            if (command_has_redirection(args, argsc) != -1){
                launch_with_redirection(args, argsc);
            }
            else {
                launch_program(args, argsc);
            }

            reap();
        }
    }

    return 0;
    
}
