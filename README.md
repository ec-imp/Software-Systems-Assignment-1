# S3 Shell

S3 is a Unix shell written in C for ELEC50014 Software Systems Assignment 1. It supports the seven core assignment sections and adds double quotes, filename globbing, combined redirection, tee shortcuts, a custom prompt, and command history.

## Build and run

From the project directory, compile and start S3 in your normal terminal:

```sh
gcc s3.c s3main.c -o s3
./s3
```

The default prompt shows the current working directory. You can also run `sh run.sh` to build S3 and start it with the prompt `s3% `. You need a C compiler and a Unix-like environment with the usual command-line utilities. The tee shortcuts use the system `tee` program.

To run a command or batch and return to your normal terminal, use `-c`:

```sh
./s3 -c 'echo first ; echo second'
```

## Core features

Run the examples in this section inside S3. Start by making a directory for the example files:

```sh
mkdir -p s3-demo
cd s3-demo
```

Use a space or tab on both sides of `|`, `<`, `>`, `>>`, `>+`, and `>>+`.

### 1. Basic commands

S3 runs external programs with arguments and waits for them to finish. Use the built-in `exit` command when you are done.

```sh
echo hello
pwd
```

### 2. Input, output, and append redirection

`<` reads from a file. `>` creates or overwrites a file. `>>` creates a file if needed and appends to it.

```sh
echo banana > unsorted.txt
echo apple >> unsorted.txt
cat < unsorted.txt
```

The last command prints `banana` followed by `apple`, each on its own line.

### 3. Changing directories

`cd directory` changes to the named directory. `cd` on its own goes to your home directory. `cd -` returns to the previous working directory and prints that path.

```sh
mkdir -p "example folder"
cd "example folder"
pwd
cd -
cd
pwd
cd -
```

The first `pwd` shows the folder with a space in its name. The second shows your home directory. The last `cd -` takes you back to `s3-demo`.

### 4. Pipelines

A pipe connects one command's standard output to the next command's standard input. Pipeline stages run concurrently, so the reader can consume output while the writer is still running. Individual stages can also use file redirection.

```sh
echo hello | wc -l
yes hello | head -n 100000 | wc -l
cat < unsorted.txt | sort | head -n 1 > first.txt
cat first.txt
```

The first two pipelines count 1 and 100,000 lines. The third reads from `unsorted.txt` and saves the first sorted line, `apple`, in `first.txt`.

### 5. Batched commands

Separate commands with `;` to run them in order. An external command that fails does not stop the next command in the batch.

```sh
echo first ; echo second
s3_nonexistent_demo_command ; echo still running
```

The second line reports that the first command could not be run, then prints `still running`.

### 6. Subshells

Parentheses run a command group in a separate S3 process. A directory change inside that group stays in the subshell. A group can also send its combined output into a pipeline.

```sh
pwd ; (cd /tmp ; pwd) ; pwd
(cat < unsorted.txt ; echo cherry) | sort
```

The first example prints the demo directory, the temporary directory, and then the demo directory again. The pipeline sorts the group's output and prints `apple`, `banana`, and `cherry` on separate lines.

### 7. Nested subshells

A subshell can contain another subshell. Each starts in the working directory of the shell that launched it.

```sh
pwd ; (cd /tmp ; pwd ; (cd / ; pwd) ; pwd) ; pwd
```

This prints the demo directory, the temporary directory, `/`, the temporary directory again, and finally the demo directory.

## Extensions

### Double quotes

Double quotes keep spaces and shell operators inside one argument. S3 removes the surrounding quotes before passing the argument to the command.

```sh
printf "<%s>\n" "two words"
echo "hello; world | (example)"
```

The first command prints `<two words>` on one line. The second prints the punctuations/operators as text.

### Filename globbing

In external command arguments, an unquoted `*` matches zero or more characters and an unquoted `?` matches one character. Quoted wildcards and unmatched patterns are passed through literally. A single argument can contain both quoted text and an unquoted wildcard.

```sh
touch "report A.txt" "report B.txt"
echo *.txt
echo "*.txt"
echo "report "?.txt
echo no_match_12345*.txt
```

`*.txt` matches the `.txt` files in the current directory. `"report "?.txt` matches both report files, and the last two examples print their patterns literally.

### Combined redirection

A command can read from one file and write to another. Redirections are applied from left to right. If two output redirections are used, the later one receives the output and the earlier file is still opened.

```sh
sort < unsorted.txt > sorted.txt
cat sorted.txt
echo hello > empty.txt > greeting.txt
wc -c < empty.txt
cat greeting.txt
```

`sorted.txt` contains `apple` then `banana`. `empty.txt` has zero bytes and `greeting.txt` contains `hello`.

### Tee shortcuts

`>+` writes a copy of the output to one or more files, overwriting them. `>>+` appends to the files. Both pass the same output onward to the next pipeline stage or to the terminal at the end of the pipeline. You can combine several shortcuts on one line.

```sh
echo first >+ copy.txt second-copy.txt
echo second >>+ copy.txt
cat copy.txt
cat second-copy.txt
echo hello >+ copy.txt >>+ log.txt | wc -l
```

Before the last command, `copy.txt` contains two lines and `second-copy.txt` contains only `first`. The last command writes `hello` to `copy.txt`, appends it to `log.txt`, and prints a line count of 1.

### Command history

`history` displays numbered input lines from the current interactive session.
S3 saves them in a file specifically named`command_history.txt` and placed beside the executable, so changing directories keeps tracking the same history file. Starting a new interactive session clears/creates that file.

```sh
history
exit
```

After exiting S3, you can view the saved history from your normal terminal in the project directory with `./s3 -c history`. This leaves the saved file intact.

### Custom prompt

Set the lowercase `s3_prompt` environment variable when launching S3 from your normal terminal:

```sh
s3_prompt='custom% ' ./s3
```

## Invalid input and limits

Try these lines separately inside S3:

```sh
echo hello |
echo hello <
echo hello >+
echo hello )(
(echo unfinished
echo skipped ; echo "unfinished
```

The first three lines report `Invalid command`. The next two report invalid or unclosed parentheses. The last line reports an unclosed quotation and skips the whole batch, including `echo skipped`.

S3 accepts up to 1,023 bytes of command text per line. It reports `Command too long` for longer input. You can check that from your normal terminal:

```sh
./s3 -c "$(printf '%1024s' x)"
```

With `-c`, oversized input, unbalanced parentheses, and unclosed quotes give exit status 1. A batch can finish with status 0 even if an individual command reports an error.

## Source files

- `s3main.c` starts the shell, sets up the history file, and handles interactive input and `-c`.
- `s3.c` implements parsing, built-in commands, process launching, pipes, redirection, and the extensions.
- `s3.h` declares the shared functions and constants.
