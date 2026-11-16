#include "s3.h"

void init_lwd(char lwd[])
{
    getcwd(lwd, MAX_PROMPT_LEN - 6);
}

void construct_shell_prompt(char shell_prompt[], char lwd[])
{
    char cwd[MAX_PROMPT_LEN - 6];
    if (getcwd(cwd, MAX_PROMPT_LEN - 6) == NULL)
    {
        perror("getcwd");
        snprintf(shell_prompt, MAX_PROMPT_LEN, "[?]$ ");
        return;
    }

    snprintf(shell_prompt, MAX_PROMPT_LEN, "[%s]$ ", cwd);
}

/// Prints a shell prompt and reads input from the user
void read_command_line(char line[], char lwd[])
{
    char shell_prompt[MAX_PROMPT_LEN];
    construct_shell_prompt(shell_prompt, lwd);
    printf("%s", shell_prompt);

    /// See man page of fgets(...)
    if (fgets(line, MAX_LINE, stdin) == NULL)
    {
        perror("fgets failed");
        exit(1);
    }
    /// Remove newline (enter)
    line[strlen(line) - 1] = '\0';
}

int command_with_redirection(char line[])
{
    const char *redirectors = "<>";
    return (strpbrk(line, redirectors) != NULL); // strpbrk checks the line for either a < or a >. returns 1 if present
}

void parse_command(char line[], char *args[], int *argsc)
{
    /// Implements simple tokenization (space delimited)
    /// Note: strtok puts '\0' (null) characters within the existing storage,
    /// to split it into logical cstrings.
    /// There is no dynamic allocation.

    /// See the man page of strtok(...)
    char *token = strtok(line, " ");
    *argsc = 0;
    while (token != NULL && *argsc < MAX_ARGS - 1)
    {
        args[(*argsc)++] = token;
        token = strtok(NULL, " ");
    }

    args[*argsc] = NULL; /// args must be null terminated
}

int redirection_index(char *args[])
{
    int i = 0;
    while (args[i] != NULL)
    {
        if ((strcmp(args[i], "<") == 0) || (strcmp(args[i], ">") == 0) || (strcmp(args[i], ">>") == 0))
        {
            return i;
        }
        i++;
    }
    return -1;
}

int is_cd(char line[])
{
    char line_copy[MAX_LINE];
    strcpy(line_copy, line); // pass by copy to ensure that original line is not tampered with
    char *token = strtok(line_copy, " ");

    return token != NULL && strcmp(token, "cd") == 0;
}

void run_cd(char *args[], int argsc, char lwd[])
{
    char temp[MAX_PROMPT_LEN - 6];
    if (getcwd(temp, sizeof(temp)) == NULL)
    {
        perror("cd");
        return;
    }

    char *target;
    int print_dir = 0;
    if (argsc == 1)
    {
        target = getenv("HOME");
    }
    else if (strcmp(args[1], "-") == 0)
    {
        target = lwd;
        print_dir = 1;
    }
    else
    {
        target = args[1];
    }

    if (target == NULL)
    {
        fprintf(stderr, "cd: HOME not set\n");
        return;
    }

    if (chdir(target) == 0)
    {
        if(print_dir){
            printf("%s\n", target);
        }
        strcpy(lwd, temp);
    }
    else
    {
        perror("cd");
    }
}

/// Launch related functions
void child(char *args[], int argsc)
{
    execvp(args[0], args);
    perror("execvp");
    _exit(1);
}

void child_with_redirection(char *args[], int argsc)
{
    int index = redirection_index(args);
    if (index < 0)
    {
        fprintf(stderr, "no operator found \n");
        _exit(1);
    }
    if (index == 0 || index >= argsc -1)
    {
        fprintf(stderr, "Invalid command\n");
        _exit(1);
    }

    char *op = args[index];
    char *file = args[index + 1];

    int flags, target;
    if(strcmp(op, "<") == 0)
    {
        flags = O_RDONLY;
        target = STDIN_FILENO;
    }
    else if(strcmp(op, ">") == 0)
    {
        flags = O_WRONLY | O_CREAT | O_TRUNC;
        target = STDOUT_FILENO;
    }
    else if(strcmp(op, ">>") == 0)
    {
        flags = O_WRONLY | O_CREAT | O_APPEND;
        target = STDOUT_FILENO;
    }
    else
    {
        fprintf(stderr, "unknown redirection operator \n");
        _exit(1);
    }

    int fd = open(file, flags, 0644);
    if (fd < 0)
    {
        perror(file);
        _exit(1);
    }
    if(dup2(fd, target) < 0)
    {
        perror("dup2");
        _exit(1);
    }
    close(fd);

    for (int i = index; i +2 < argsc; i++){
            args[i] = args[i + 2];
    }

    argsc -= 2;
    args[argsc] = NULL;
    child(args, argsc);
}

void launch_program(char *args[], int argsc)
{
    if (argsc == 0)
    { // return if empty line
        return;
    }

    if (strcmp(args[0], "exit") == 0)
    { // exit function
        exit(0);
    }

    int rc = fork();
    if (rc < 0)
    {
        perror("fork");
        exit(1);
    }
    else if (rc == 0)
    { // child
        child(args, argsc);
    }
    else
    {               // parent
        wait(NULL); // reap the child
    }
}

void launch_program_with_redirection(char *args[], int argsc)
{
    if (argsc == 0)
    { // return if empty line
        return;
    }

    if (strcmp(args[0], "exit") == 0)
    { // exit function
        exit(0);
    }

    int rc = fork();
    if (rc < 0)
    {
        perror("fork");
        exit(1);
    }
    else if (rc == 0)
    { // child
        child_with_redirection(args, argsc);
    }
    else
    {               // parent
        wait(NULL); // reap the child
    }
}
