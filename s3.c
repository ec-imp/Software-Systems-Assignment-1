#include "s3.h"

//a helper to remove double quotes
void remove_double_quotes(char text[])
{
    int write = 0;

    for (int read = 0; text[read] != '\0'; read++) {
        if (text[read] != '"') {
            text[write] = text[read];
            write++;
        }
    }

    text[write] = '\0';
}

void init_lwd(char lwd[])
{
    getcwd(lwd, MAX_PROMPT_LEN - 6);
}

int is_cd(char line[])
{
    char line_copy[MAX_LINE];
    strcpy(line_copy, line);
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

    if (argsc > 1){
        remove_double_quotes(args[1]);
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

//contruct shell prompt with either the env varibale custom_prompt or the current working directory
void construct_shell_prompt(char shell_prompt[])
{
    char *custom_prompt = getenv("s3_prompt");
    if (custom_prompt != NULL){
        snprintf(shell_prompt, MAX_PROMPT_LEN, "%s", custom_prompt);
        return;
    }

    char cwd[MAX_PROMPT_LEN - 6];
    if (getcwd(cwd, MAX_PROMPT_LEN - 6) == NULL)
    {
        perror("getcwd");
        snprintf(shell_prompt, MAX_PROMPT_LEN, "[?]$ ");
        return;
    }

    snprintf(shell_prompt, MAX_PROMPT_LEN, "[%s]$ ", cwd);
}


//save user inputs to line, save command history
void read_command_line(char line[])
{
    char shell_prompt[MAX_PROMPT_LEN];
    construct_shell_prompt(shell_prompt);
    printf("%s", shell_prompt);

    if (fgets(line, MAX_LINE, stdin) == NULL)
    {
        perror("fgets failed");
        exit(1);
    }

    char *newline = strchr(line, '\n');

    if (newline != NULL) {
        *newline = '\0';
    }
    else {
        int next = getchar();

        if (next != '\n' && next != EOF) {

            while ((next = getchar()) != '\n' && next != EOF) {
            }

            fprintf(stderr, "Command too long\n");
            line[0] = '\0';
            return;
        }
    } 

    //save non-empty commands to command_history.txt
    if (line[0] != '\0' && isatty(STDIN_FILENO)){
        FILE *command_history = fopen(history_path, "a");

        if (command_history == NULL){
            perror("command_history.txt");
        }
        else {
            fprintf(command_history, "%s\n", line);
            fclose(command_history);
        }
    }
}

//parse line into args[],
void parse_command(char line[], char *args[], int *argsc)
{

    int i = 0;
    *argsc = 0;

    while(*argsc < MAX_ARGS - 1){

        while(line[i] == ' ' || line[i] == '\t'){
            i++;
        }

        if(line[i] == '\0'){
            break;
        }

        args[*argsc] = &line[i];
        (*argsc)++;

        //checks for quotations and parentheses
        int in_quotes = 0;
        int in_parentheses = 0;

        while (line[i] != '\0') {
            if (line[i] == '"') {
                in_quotes = !in_quotes;
            }
            if (!in_quotes && (line[i] == '(')) {
                in_parentheses++; //use this instead of =!in_parentheses to support nested subshells and identify invalid parentheses contructions
            }
            if (!in_quotes && (line[i] == ')')){
                in_parentheses--;
            }
            if (!in_quotes && !in_parentheses && (line[i] == ' ' || line[i] == '\t')) {
                line[i] = '\0';
                i++;
                break;
            }
            i++;
        }
    }
    args[*argsc] = NULL;
}

//quoted wildcards and unmatched patterns are passed through literally
int build_glob_pattern(const char arg[], char pattern[])
{
    int write = 0;
    int in_quotes = 0;
    int has_wildcard = 0;

    for (int read = 0; arg[read] != '\0'; read++){
        char c = arg[read];

        if (c == '"'){
            in_quotes = !in_quotes;
            continue;
        }

        int wildcard = (c == '*' || c == '?');

        if (wildcard && !in_quotes){
            has_wildcard = 1;
        }

        if ((wildcard && in_quotes) || c == '\\' || c == '[' || c == ']'){
            pattern[write++] = '\\';
        }

        pattern[write++] = c;
    }

    pattern[write] = '\0';
    return has_wildcard;
}

//launch related functions: subsehlls, globbing. called inside various launch functions
void child(char *args[], int argsc)
{
    if (args[0][0] == '('){
        
        if (args[0][strlen(args[0])-1] != ')' || argsc != 1){
            fprintf(stderr, "Invalid subshell\n");
            _exit(1);
        }

        //remove parentheses before execvp
        args[0][strlen(args[0])-1] = '\0';
        char *subshell_args[] = {s3_path, "-c", args[0]+1, NULL};

        execvp(s3_path, subshell_args);
        perror("execvp");
        _exit(1);
    }

    //expand arguments from globbing
    char *expanded_args[MAX_ARGS];
    glob_t matches[MAX_ARGS] = {0};
    int expanded_argsc = 0;
    char pattern[2 * MAX_LINE];

    for (int i = 0; i < argsc; i++){
        if (i > ARG_PROGNAME && build_glob_pattern(args[i], pattern)){
            int result = glob(pattern, 0, NULL, &matches[i]);

            if (result == 0){
                for (size_t j = 0; j < matches[i].gl_pathc; j++){
                    if (expanded_argsc >= MAX_ARGS - 1){
                        fprintf(stderr, "Too many arguments after expansion\n");
                        _exit(1);
                    }
                    expanded_args[expanded_argsc++] = matches[i].gl_pathv[j];
                }
                continue;
            }

            if (result != GLOB_NOMATCH){
                fprintf(stderr, "Could not expand pattern: %s\n", args[i]);
                _exit(1);
            }
        }

        if (expanded_argsc >= MAX_ARGS - 1){
            fprintf(stderr, "Too many arguments after expansion\n");
            _exit(1);
        }
        remove_double_quotes(args[i]); //remove quotations before passing the arguments and execvp
        expanded_args[expanded_argsc++] = args[i];
    }

    expanded_args[expanded_argsc] = NULL;
    execvp(expanded_args[ARG_PROGNAME], expanded_args);

    //won't reach here after successful execvp 
    perror("execvp");
    _exit(1);
}

//base launch function
void launch_program(char *args[], int argsc)
{
    if(argsc == 0){
        return;
    }
    //implementation of "exit" command
    if( strcmp(args[0], "exit")==0){
        exit(0);
    }
    pid_t pid = fork();
    if(pid == 0){
        child(args, argsc); //execvp inside child()
    }
    if(pid < 0){
        perror("fork");
    }
}

//helper to detect redirections, return the first-found operator's index, -1 if not found
int command_has_redirection(char *args[], int argsc){
    for (int i =0; i < argsc; i++){
        if ( strcmp(args[i], ">")==0 || strcmp(args[i], ">>")==0 || strcmp(args[i], "<")==0){
            return i;
        }
    }
    return -1;
}


void launch_with_redirection(char *args[], int argsc){
    
    pid_t pid = fork();
    if (pid < 0){
        perror("fork");
        return;
    }

    if (pid == 0){
        while(1){
            int index = command_has_redirection(args, argsc);
            if (index == -1){
                break;
            }

            if (index == 0 || index >= argsc -1 || command_has_redirection(args + index + 1, 1) != -1){
                fprintf(stderr, "Invalid command\n");
                _exit(1);
            }

            char *operator = args[index];
            char *filename = args[index+1];
            remove_double_quotes(filename); //for filenames that include whitespaces, "my file.txt"
            //redirections
            if(strcmp(operator, ">")==0){
                int fd = open(filename, O_WRONLY | O_TRUNC | O_CREAT, 0644); 
                if(fd == -1){
                    perror(filename);
                    _exit(1);
                }
                
                if (dup2(fd, STDOUT_FILENO) == -1){
                    perror("dup2");
                    close(fd);
                    _exit(1);
                }
                close(fd);
            }
            if(strcmp(operator, ">>")==0){
                int fd = open(filename, O_WRONLY | O_APPEND | O_CREAT, 0644);
                if(fd == -1){
                    perror(filename);
                    _exit(1);
                }
                if (dup2(fd, STDOUT_FILENO) == -1){
                    perror("dup2");
                    close(fd);
                    _exit(1);
                }
                close(fd);

            }
            if(strcmp(operator, "<")==0){
                int fd = open(filename, O_RDONLY); //read only for < type operations
                if(fd == -1){
                    perror(filename);
                    _exit(1);
                }        
                if(dup2(fd, STDIN_FILENO) == -1){
                    perror("dup2");
                    _exit(1);
                };
                close(fd);
            }

            //remove the redirection oprator and its filename
            for (int i = index; i + 2 < argsc; i++){
                args[i] = args[i + 2];
            }

            argsc -= 2;
            args[argsc] = NULL;
        }
        child(args, argsc);
    }
}

//pipe detection, return the index of the first-found operator
int command_has_pipe(char *args[], int argsc){
    for (int i=0; i < argsc; i++){
        if(strcmp(args[i], "|")==0){
            return  i;
        }
    }
    return -1;
}

//launch function used by piped commands, with rediretions detection inside
void launch_with_pipes(char *args[], int argsc)
{
    char **commands[MAX_ARGS];
    int commandc[MAX_ARGS];
    int command_count = 0;
    int start = 0;

    for (int i = 0; i < argsc; i++) {
        if (strcmp(args[i], "|") == 0) {
            
            if (i == start || i == argsc - 1) {
                fprintf(stderr, "Invalid command\n");
                return;
            }
            commands[command_count] = args + start;
            commandc[command_count] = i - start;
            args[i] = NULL; //replace operator | with NULL

            command_count++;
            start = i + 1;
        }
    }
    commands[command_count]= args + start;
    commandc[command_count]= argsc -start;
    command_count ++;

    int fd[MAX_ARGS-1][2];

    for(int i = 0; i < command_count -1; i++){
        if(pipe(fd[i])==-1){
            perror("pipe");

            for (int j = 0; j < i; j++){
                close(fd[j][0]);
                close(fd[j][1]);
            }

            return;
        }
    }

    int running_childs = 0;
    for (int i = 0; i < command_count; i++) {
        pid_t pid = fork();

        if (pid == -1) {
            perror("fork");
            break;
        }

        if (pid == 0) {
            if (i > 0) {
                if (dup2(fd[i - 1][0], STDIN_FILENO) == -1) {
                    perror("dup2");
                    _exit(1);
                }
            }

            if (i < command_count - 1) {
                if (dup2(fd[i][1], STDOUT_FILENO) == -1) {
                    perror("dup2");
                    _exit(1);
                }
            }

            //close the original pipe descriptors inherited from the parent.
            for (int j = 0; j < command_count - 1; j++) {
                close(fd[j][0]);
                close(fd[j][1]);
            }

            if (command_has_redirection(commands[i], commandc[i]) != -1) {
                //the redirection launch function forks another child. wait for it, then exit this stage.
                launch_with_redirection(commands[i], commandc[i]);
                wait(NULL);
                _exit(0);
            }
            else {
                child(commands[i], commandc[i]);
            }
        }

        running_childs ++;
    }

    //close parent's fd before waiting
    for (int j = 0; j < command_count - 1; j++) {
        close(fd[j][0]);
        close(fd[j][1]);
    }

    //wait for children that started, in case fork failed.
    for(int i = 0; i < running_childs; i ++){
        wait(NULL);
    }
}

//the integrated general execution function for all commands, has various detections and launches inside
void execute_command (char line[], char lwd[]){
    char *args[MAX_ARGS]; 
    int argsc;

    parse_command(line, args, &argsc);

    if (argsc == 0){
        return;
    }

    //"history" command: print all commands used in the current session with numbers
    if (argsc == 1 && strcmp(args[0], "history") == 0){
        print_history();
        return;
    }

    //for commands with tee shortcuts, declared later
    if (command_has_tee(args, argsc) != -1){
        launch_with_tee(args, argsc);
    }
    //cd commands
    else if (strcmp(args[0], "cd") == 0){
        run_cd(args, argsc, lwd);
    }
    //pipe commands
    else if (command_has_pipe(args, argsc) != -1){
        launch_with_pipes(args, argsc);
    }
    //redirections
    else {
        if (command_has_redirection(args, argsc) != -1){
            launch_with_redirection(args, argsc);
        }
        //plain commands reach here
        else {
            launch_program(args, argsc);
        }
        //wait for child processes that are started by launch functions to return to execute_command()
        reap();
    }
}

//split a batched line into multiple commands and execute in order. avoid ';' that are inside a () and ""
int batch_execute(char line[], char lwd[]){

    int offset [MAX_LINE];
    offset[0] = 0;
    int count = 1;
    int in_quotes = 0;
    int in_parentheses = 0;

    for (int i = 0; line[i] != '\0'; i++){
        if(line[i] == '"'){
            in_quotes = !in_quotes;
        }
        if(!in_quotes && (line[i] == '(')){
            in_parentheses++;
        }
        if(!in_quotes && (line[i] == ')')){
            in_parentheses--;
        }
        if(in_parentheses < 0){
            fprintf(stderr, "Invalid parentheses\n");
            return 1;
        }
        if(line[i] == ';' && !in_quotes && !in_parentheses){
            line[i] = '\0';
            offset[count++] = i + 1;
        }
    }

    if (in_quotes) {
        fprintf(stderr, "Unclosed quotation\n");
        return 1;
    }

    if (in_parentheses != 0) {
        fprintf(stderr, "Unclosed parentheses\n");
        return 1;
    }

    for(int i = 0; i < count; i++){
        execute_command(line+offset[i], lwd);  
    }
    return 0;
}

//implementation of command "history"
void print_history(void){

    FILE *command_history = fopen(history_path, "r");
    if (command_history == NULL){
        perror("command_history.txt");
        return;
    }

    char line[MAX_LINE + 1];
    int number = 1;

    while (fgets(line, sizeof(line), command_history) != NULL){
        printf("%d  %s", number, line);
        number++;
    }

    fclose(command_history);
}

//detection for tee shortcuts >+ and >>+, return index of first found
int command_has_tee(char *args[], int argsc){
    for (int i = 0; i < argsc; i++){
        if (strcmp(args[i], ">+") == 0 || strcmp(args[i], ">>+") == 0){
            return i;
        }
    }
    return -1;
}

//launch function for tee shortcuts. translate tee shortcuts to regular tee commands
void launch_with_tee(char *args[], int argsc){

    char *tee_args[MAX_ARGS];
    char pipe_command[] = "|";
    char tee_command[] = "tee";
    char append_option[] = "-a";
    char end_options[] = "--";
    int index = 0;

    for (int i = 0; i < argsc; i ++){

        int is_append = (strcmp(args[i], ">>+") == 0);

        if (!is_append && strcmp(args[i], ">+") !=0){
            tee_args[index++] = args[i];
            if (index >= MAX_ARGS){
                fprintf(stderr, "Too many arguments\n");
                return;
            }
            continue;
        }

        if (i == 0 ||
            i == argsc - 1||
            command_has_pipe(args + i + 1, 1) != -1 ||
            command_has_redirection(args + i + 1, 1) != -1 ||
            command_has_tee(args + i + 1, 1) != -1){
            fprintf(stderr, "Invalid command\n");
            return;
        }

        if (index + 4 + is_append >= MAX_ARGS){
            fprintf(stderr, "Too many arguments\n");
            return;
        }

        tee_args[index++] = pipe_command;
        tee_args[index++] = tee_command;
        if (is_append){
            tee_args[index++] = append_option;
        }
        tee_args[index++] = end_options;
        tee_args[index++] = args[i + 1];
        i++;
    }

    tee_args[index] = NULL;
    //launch with pipe after translation
    launch_with_pipes(tee_args, index);
}
