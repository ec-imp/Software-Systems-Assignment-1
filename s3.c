#include "s3.h"

///Simple for now, but will be expanded in a following section
void construct_shell_prompt(char shell_prompt[])
{
    strcpy(shell_prompt, "[s3]$ ");
}

///Prints a shell prompt and reads input from the user
void read_command_line(char line[])
{
    char shell_prompt[MAX_PROMPT_LEN];
    construct_shell_prompt(shell_prompt);
    printf("%s", shell_prompt);

    ///See man page of fgets(...)
    if (fgets(line, MAX_LINE, stdin) == NULL)
    {
        perror("fgets failed");
        exit(1);
    }
    ///Remove newline (enter)
    line[strlen(line) - 1] = '\0';
}

int command_with_redirection(char line[])
{
    const char *chars = "<>";
    return (strpbrk(line, chars) != NULL); // strpbrk checks the line for either a < or a >. returns 1 if present
}

void parse_command(char line[], char *args[], int *argsc)
{
    ///Implements simple tokenization (space delimited)
    ///Note: strtok puts '\0' (null) characters within the existing storage, 
    ///to split it into logical cstrings.
    ///There is no dynamic allocation.

    ///See the man page of strtok(...)
    char *token = strtok(line, " ");
    *argsc = 0;
    while (token != NULL && *argsc < MAX_ARGS - 1)
    {
        args[(*argsc)++] = token;
        token = strtok(NULL, " ");
    }
    
    args[*argsc] = NULL; ///args must be null terminated
}

int redirection_detection(char *args, int *argsc)    // TODO
{
    for(int i=0; i < argsc; i++){
        if((strcmp(args[i], "<") == 0) || (strcmp(args[i], ">") == 0) || (strcmp(args[i], ">>") == 0)){
            return i;
        }
        return -1;
    }
}

///Launch related functions
void child(char *args[], int argsc)
{
    execvp(args[0], args);
    perror("execvp");
    _exit(1);
}

void child_with_output_redirected(char *args[], int argsc)    // TODO
{
    execvp(args[0], args);
    perror("execvp");
    _exit(1);
}

void child_with_input_redirected(char *args[], int argsc)    // TODO
{
    execvp(args[0], args);
    perror("execvp");
    _exit(1);
}

void launch_program(char *args[], int argsc)
{
    if (argsc == 0) { // return if empty line
        return;
    }

    if (strcmp(args[0], "exit") == 0) { // exit function
        exit(0);
    }

    int rc = fork();
    if (rc < 0) {
        perror("fork");
        exit(1);
    } 
    else if (rc == 0) { // child
        child(args, argsc);
    } 
    else { // parent
        wait(NULL); //reap the child
    }
}

void launch_program_with_redirection(char *args[], int argsc)    // TODO
{
    if (argsc == 0) { // return if empty line
        return;
    }

    if (strcmp(args[0], "exit") == 0) { // exit function
        exit(0);
    }

    int rc = fork();
    if (rc < 0) {
        perror("fork");
        exit(1);
    } 
    else if (rc == 0) { // child
        child_with_input_redirected(args, argsc);
        child_with_output_redirected(args, argsc);
    } 
    else { // parent
        wait(NULL); //reap the child
    }
}
