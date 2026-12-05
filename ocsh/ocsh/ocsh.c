#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <unistd.h>
#include <pwd.h>
#include <limits.h>
#include <fcntl.h>
#include <sys/wait.h>

// Function to check the existence of the file specified in filename.
bool fileExists (const char *filename) {
    return access(filename, F_OK);
}


//Builtin functions
static void say(int argCount, char* arg[]) {
    for (int i = 1; i < argCount; i++) {
        printf("%s ", arg[i]);
    }
    printf("\n");
}
static void type(int argCount, char* arg[], size_t nbuiltins, char* builtins[]) {
        for (int i = 1; i < argCount; i++) {
            bool isBuiltIn = false;
            for (int j = 0; j < nbuiltins; j++) {
                if (strcmp(arg[i], builtins[j]) == 0) {
                    isBuiltIn = true;
                    break;
                }
            }
            if (isBuiltIn) {
                printf("%s is a shell builtin\n", arg[i]);
            }
            else {
                printf("%s is not a shell builtin\n", arg[i]);
            }
        }
}
static void path() {
    printf("%s\n", getenv("PWD"));
}
static void info(int nbuiltins, char* builtins[], char* commandArgs[], char* commandUsage[]) {
    printf("%-15s %-15s %-15s\n", "Commands", "Arguments", "Usage");
    for (int i = 0; i < nbuiltins; i++) {
        printf("%-15s %-15s %-15s\n", builtins[i], commandArgs[i], commandUsage[i]);
    }
}
static void past(char histFile[]) {
    FILE *file = fopen(histFile, "r");
    if (file == NULL) {
        printf("Can't open history file\n");
    }
    else {
        char line[256];
        while (fgets(line, sizeof(line), file) != NULL) {
            printf("%s", line);
        }
        fclose(file);
    }
}


char* makePath(char* arg) {
    char *filePath;
    char *pathEx;

    //This function returns a filepath.
    //It's sole purpose is to read the argument passed to it from the redirection section in interpretCommand() to give the use the ability to use ~ as a shortcut for the home directory
    if (arg == NULL) {
        printf("Can't read NULL path\n");
        return NULL;
    }
    else if (strncmp(arg, "~/", 2) == 0) {
        pathEx = strpbrk(arg, "/");
        size_t pathLen = strlen(getenv("HOME")) + strlen(pathEx) + 1;
        char* fullPath = malloc(pathLen);

        if (fullPath == NULL) {
            printf("Memory allocation failed\n");
            return NULL;
        }
        else {
            strcpy(fullPath, getenv("HOME"));
            strcat(fullPath, pathEx);

            filePath = fullPath;
        }
        return filePath;
    }
    else {
        return arg;
    }
}
static void interpretCommand(char* arg[], int argCount, int terminal, int keyboard, int commandCount) {

    // List of shell builtins.
    const char *builtins[] = {"say", "type", "quit", "path", "go", "past", "info"};
    const char *commandArgs[] = {"[arg ...]", "name", "", "", "[dir]", "", ""};
    const char *commandUsage[] = {"Display a line of text",
        "Write a description of command type",
        "Cause the shell to exit",
        "Display current working directory",
        "Change the working directory",
        "Write command history",
        "Display command info"};
    size_t nbuiltins = sizeof(builtins) / sizeof(builtins[0]);

    // List of external command aliases
    char *alias[7][2] = {{"list", "ls"}, {"show", "cat"}, {"copy", "cp"}, {"move", "mv"}, {"del", "rm"}, {"newdir", "mkdir"}, {"newfile", "touch"}};

    // We retrieve the UID of the current user
    unsigned int UID = getuid();

    struct passwd *pw = getpwuid(UID);
    char *userDir = pw->pw_dir;

    // Variables that will be used to change the CWD.
    char *target_dir = NULL;
    char currentDir[PATH_MAX];
    char *pathEx;

    // Defining the path for the command history file.
    char histFile[256];
    strcpy(histFile, userDir);
    strcat(histFile, "/.ocsh_history.txt");

    // Variable to store last error message.
    char *error_Msg;

     /*The following if statements only check the first argument (arg[0]) to run the appropriate command,
            the rest of the arguments will be processed inside the command itself*/
            if (strcmp(arg[0], "go") == 0) {
            while (1) {
                    if (argCount > 2) {
                    printf("go : too many arguments\n");    // If that is the case, we return an error and go back to REPL.
                    break;
                    }
                    if (getcwd(currentDir, sizeof(currentDir)) == NULL) { // We save the working directory before making any changes
                        printf("getcwd : working directory doesnt exist\n");
                        break;
                    }

                    if (arg[1] == NULL || strcmp(arg[1], "~") == 0) {
                        target_dir = getenv("HOME");
                        if (target_dir == NULL) {
                            printf("Home directory not set\n");
                            break;
                        }
                    } // Going to HOME directory
                    else if (strcmp(arg[1], "-") == 0) {
                        target_dir = getenv("OLDPWD");
                        if (target_dir == NULL) {
                            printf("OLDPWD not set\n");
                            break;
                        }
                    } // Going to previous working directory
                    else if (strncmp(arg[1], "~/", 2) == 0) {
                        if (getenv("HOME") == NULL) {
                            printf("Home directory not set\n");
                            break;
                        }
                        pathEx = strpbrk(arg[1], "/");
                        size_t pathLen = strlen(getenv("HOME")) + strlen(pathEx) + 1;
                        char* fullPath = malloc(pathLen);

                        if (fullPath == NULL) {
                            printf("Memory allocation failed\n");
                        }
                        else {
                            strcpy(fullPath, getenv("HOME"));
                            strcat(fullPath, pathEx);

                            target_dir = fullPath;
                        }

                    }   // HOME directory extension
                    else if (strncmp(arg[1], "/", 1) == 0) {
                        target_dir = arg[1];
                    }   // Absolute path
                    else {
                        pathEx = arg[1];
                        size_t pathLen = strlen(getenv("PWD")) + strlen(pathEx) + 1;
                        char* fullPath = malloc(pathLen);

                        if (fullPath == NULL) {
                            printf("Memory allocation failed\n");
                        }
                        else {
                            strcpy(fullPath, getenv("PWD"));
                            strcat(fullPath, "/");
                            strcat(fullPath, pathEx);

                            target_dir = fullPath;
                        }
                } //Relative path

                if (chdir(target_dir) == -1) {
                    error_Msg = strerror(errno);
                    printf("%s\n", error_Msg);
                }
                else {
                    setenv("OLDPWD", currentDir, 1);
                    setenv("PWD", target_dir, 1);
                    }

                    break;

                }
            }
            else if (strcmp(arg[0], "osinfo") == 0) {
                printf("Systèmes d’Exploitation –- UIR/ESIN\n");
            }
            else if (strcmp(arg[0], "quit") == 0) {
                exit(0);
             }
            else if (strcmp(arg[0], "say") == 0) {
                   say(argCount, arg);
                }
            else if (strcmp(arg[0], "type") == 0) {
                type(argCount, arg, nbuiltins, builtins);
                }
            else if (strcmp(arg[0], "path") == 0) {
                    path();
                }
            else if (strcmp(arg[0], "info") == 0) {
                    info(nbuiltins, builtins, commandArgs, commandUsage);
                }
            else if (strcmp(arg[0], "past") == 0) {
                   past(histFile);
                }
            else {

                for (int i = 0; i < 7; i++) {
                    if (strcmp(arg[0], alias[i][0]) == 0) {
                        arg[0] = alias[i][1];
                    }
                }

                    //If we are in a pipe (commandCount > 1) and an external command has to be executed, we use execvp without fork() because we are already running it through a child process
                    if (commandCount > 1) {
                        execvp(arg[0], arg);
                    }
                    else {
                        //If we are running an external command, we create a child process that will execute it with execvp() while the parent shell waits for it to finish
                        int cid = fork();
                        if (cid == 0) {
                            if (execvp(arg[0], arg) == -1) {
                                printf("%s : command not found\n", arg[0]);
                            }
                        }
                        else {
                            waitpid(cid, NULL, 0);
                        }
                    }
                }

            //Clear standard input and output
            fflush(stdout);
            fflush(stdin);

           //Reset them to default so the shell is able to read from user input again and output to the terminal
            dup2(terminal, STDOUT_FILENO);
            dup2(keyboard, STDIN_FILENO);
            close(terminal);
            close(keyboard);
}
static void parseCommands(char *command, int commandCount) {

    int argCount; //Stores the number of arguments
    char *arg[4096];//Stores the arguments


        //We copy these values to be able to restore them later if we perform any redirections, so that the shell can go back to reading from user input and printing to the terminal
        int terminal = dup(1);//File descriptor for terminal output
        int keyboard = dup(0);//File descriptor for user input

            // Parsing commands into individual arguments
            argCount = 0;
            char* token = strtok(command, " "); //We use strtok() to separate the first argument using spaces as delimiters
            while (token != NULL) {
                arg[argCount++] = token; //The first argument is stored in arg[0], then we loop through all of them until the value of token become NULL (no more arguments left to store)
                token = strtok(NULL, " ");//Passing NULL to strtok() uses it's previous value to keep going through the arguments
            }
            arg[argCount] = NULL;//We make sure the value that follows the last argument is NULL

        // Redirections : We will loop through the arguments list to check if any of the arguments correspond to a redirection operator
        for (int i = 0; i < argCount; i++) {
            //Overwrite redirection : redirects input to the specified file and overwrites it
            if (strcmp(arg[i], ">") == 0) {

                //We stop at the redirection operator then check the argument that follows it by incrementing i (i++), it will be used as the path for the file we wish to redirect to
                i++;

                //O_WRONLY makes the file be opened in write mode (we don't need to read from it), O_CREAT makes sure it's created if it doesn't already exist, and O_TRUNC makes us overwrite it
                //makePath(arg[i]) : we pass the argument that comes after the redireciton operator to the makePath() function (Go read the comments in it for explanation of what it does)
                int file = open(makePath(arg[i]), O_WRONLY | O_CREAT | O_TRUNC, 0640);

                //dup2 here will redirect the command's standard output (STDOUT_FILENO) to the specified file, we then close the leftover file descriptor with close(file)
                dup2(file, STDOUT_FILENO);
                close(file);
            }
            //Append redirection : redirects input to the specified file without overwriting its contents
            //The only difference here is using O_APPEND instead of O_TRUNC to write to the file from the end instead of overwriting it
            else if (strcmp(arg[i], ">>") == 0) {
                i++;
                int file = open(makePath(arg[i]), O_WRONLY | O_CREAT | O_APPEND, 0640);
                dup2(file, STDOUT_FILENO);
                close(file);
            }
            //Input redirection : makes our command read from a file instead of user input
            else if (strcmp(arg[i], "<") == 0) {
                i++;

                //Here we instead open the file in reading mode
                int file = open(makePath(arg[i]), O_RDONLY | O_CREAT , 0640);

                //We redirect the command's standard input (STDIN_FILENO) to make it read from the specified file
                dup2(file, STDIN_FILENO);
                close(file);
            }
        }

    //Removing redirection operators and their file paths so they're not passed as arguments
    //Each time a redirection operator and it's file path are removed, we shift every other argument 2 spaces to the left to not leave gaps in the argument array
    int t = argCount;
    for (int i = 0; i < argCount; i++) {
        if (strcmp(arg[i], ">") == 0 || strcmp(arg[i], ">>") == 0 || strcmp(arg[i], "<") == 0) {
            for (int j = 0; j < 2; j++) {
                for (int n = i; n < t; n++) {
                    arg[n] = arg[n+1];
                }
            }
            argCount-=2;
            i = 0;
        }
    }


    //Ignore this block of code for now
    int bgProcessNum;
    int bgid;

    if (strcmp(arg[argCount-1], "&") == 0) {
        arg[argCount-1] = NULL;
        argCount--;
        bgid = fork();
        if (bgid != 0) {
            printf("[%d] %d\n", ++bgProcessNum, bgid);
            setpgid(bgid, bgid);
        }
        else{
            setpgid(0, 0);
            tcsetpgrp(STDIN_FILENO, getpgid(bgid));
            interpretCommand(arg, argCount, terminal, keyboard, commandCount);
            exit(0);
        }
    }

    else {
        interpretCommand(arg, argCount, terminal, keyboard, commandCount);
    }
}
static void makePipes(char* command[], int commandCount) {

    int prev_fd = -1; //This value will be used to track the read end of the previous pipe for each command
    int fd[2]; //This array will be piped to contain fd[0] (Read end) and fd[1] (Write end)

    for (int i = 0; i < commandCount; i++) {
        // Create a pipe for every command except the last one
        if (i < commandCount - 1) {
            //pipe() returns -1 if it fails
            if (pipe(fd) == -1) {
                perror("Can't create pipe\n");
                return;
            }
        }

        pid_t pid = fork();
        //fork() returns -1 if it fails
        if (pid == -1) {
            perror("Can't fork child process\n");
            return;
        }

        if (pid == 0) { // Child process
            // 1. If not the first command, read from the previous pipe
            if (prev_fd != -1) {
                dup2(prev_fd, STDIN_FILENO);
                close(prev_fd);
            }

            // 2. If not the last command, write to the current pipe
            if (i < commandCount - 1) {
                close(fd[0]); // Close unused read end
                dup2(fd[1], STDOUT_FILENO);
                close(fd[1]);
            }

            parseCommands(command[i], commandCount);
        }

        // Parent process: close descriptors it no longer needs
        if (prev_fd != -1) {
            close(prev_fd);
        }
        if (i < commandCount - 1) {
            close(fd[1]);      // Parent never writes to the pipe
            prev_fd = fd[0];   // Save read end for the next iteration
        }
    }

    // Wait for all child processes to finish
    for (int i = 0; i < commandCount; i++) {
        wait(NULL);
    }
}


//Keeping this function here just as an example of how to pipe 2 commands together, it will be removed in the final version of the code
static void makePipe(char* command[], int commandCount) {
    int fd[2];
    int cid[2];
    if (pipe(fd) == -1) {
        printf("Can't create pipe\n");
        return;
    }
    cid[0] = fork();
    if (cid[0] == 0) {
        close(fd[0]);
        dup2(fd[1], STDOUT_FILENO);
        close(fd[1]);
        parseCommands(command[0], commandCount);
    }

    cid[1] = fork();
    if (cid[1] == 0) {
        close(fd[1]);
        dup2(fd[0], STDIN_FILENO);
        close(fd[0]);
        parseCommands(command[1], commandCount);
    }

    close(fd[0]);
    close(fd[1]);
    waitpid(cid[0], NULL, 0);
    waitpid(cid[1], NULL, 0);
}


void handle_sigtstp(int sig) {
    printf("\n");
    fflush(stdout);
}

int main(int argc, char *argv[]){

    struct sigaction sa;
    sa.sa_handler = &handle_sigtstp;
    sa.sa_flags = SA_RESTART;
    sigaction(SIGTSTP, &sa, NULL);
    sigaction(SIGINT, &sa, NULL);

    // We retrieve the UID of the current user.
    unsigned int UID = getuid();

    /* The shell reads /etc/passwd and looks for the field containing a matching UID.
       All the info from the field is then stored in the passwd struct.*/
    struct passwd *pw = getpwuid(UID); //getpwuid(UID) read /etc/passwd and looks for the user matching the UID to retrieve their information
    char *userDir = pw->pw_dir; //*userDir points to the value of the user's directory path
    char *userName = pw->pw_name;//the user's name

    // Getting the hostname of the current machine.
    char hostName[256];
    gethostname(hostName, sizeof(hostName));


    char currentDir[PATH_MAX]; //Stores the current working directory

    /* We make sure that the PWD and the HOME environment variables are set to be the user's
       home directory when the shell is first launched*/
    setenv("HOME", userDir, 1);
    setenv("PWD", userDir, 1);
    chdir(userDir); //chdir sets the CWD (current working directory) to be the user's home directory

    // Defining the path for the command history file.
    char histFile[256];
    strcpy(histFile, userDir);//Copies the user's directory's path into histFile to make sure it's correctly for any user
    strcat(histFile, "/.ocsh_history.txt");//Appends the name of the file to the end of it to make the full path for the history file

    // Creates the file where command history will be written when the shell is launched (only if file doesn't exist or has been deleted).
    if (fileExists(histFile)) {
        const int hist = open(histFile, O_CREAT | O_RDWR, 0640); //the O_CREAT and R_RDWR will make sure the file is created if it doesn't exist yet, with read and write permissions for the user
        //open() returns -1 if it fails to create the file
        if (hist == -1) {
            printf("Couldn't create file : %s\n", histFile);
        }
        close(hist);
    }

    // Counts the amount of commands in the history file.
    int commandNumber = 0;
    FILE *fp = fopen(histFile, "r");//Opens the file in read mode
    //Counts each character until the end of the file (EOF)
    for (char c = fgetc(fp); c != EOF; c = fgetc(fp)){
        if (c == '\n') {
            commandNumber++; //Each new line is a new command so we increment the command counter to know the total number of commands written in the file
        }
    }
    fclose(fp); //Close the file after we're done with it

    while(1){

        char *command[4096];//Array of pointers that will contain our commands as strings
        int commandCount = 0;//Int that will track the number of commands the user has inputted (will be used for pipes)

        // Flush after every printf.
        setbuf(stdout, NULL);

        /*Checks if the CWD was successfully set to the HOME directory.
          If it has failed, then the CWD and PWD are set to the root instead*/
        if (getcwd(currentDir, sizeof(currentDir)) == NULL) { //getcwd gets the value of the CWD variable from the system and assigns it to currentDir in this case
            //If that value turns out to be NULL here, then either the HOME directory doesn't exist or failed to assigned to PWD and HOME and CWD at the start, so we set them to the root instead
            printf("Home directory not set\n");
            chdir("/");
            setenv("PWD", "/", 1);
        }

        //We reset the command array
        for (int i = 0; i < commandCount; i++) {
            command[i] = NULL;
        }

        //Shell prompt for user that depends on the CWD.
        if (strcmp(currentDir, getenv("HOME")) == 0) {
            printf("%s@%s:~$ ", userName, hostName);
        }
        else if (strncmp(currentDir, userDir, strlen(userDir)) == 0) {
            printf("%s@%s:~%s$ ", userName, hostName, currentDir + strlen(userDir));
        }
        else {
            printf("%s@%s:%s$ ", userName, hostName, currentDir);
        }

        // Read user input and delete trailing whitespace.
        char input[4096];
        fgets(input, 4096, stdin);

        //Pointers that will be used to parse user input
        char *start = input;
        char *end;
        size_t delim_len = strlen("->");

        //Check for null user input (Pressing enter with nothing written).
        if (strcmp(input, "\n") == 0) {
            printf("");
        }
        else {

        // Writes input to history file.
            FILE *file = fopen(histFile, "a"); //Opens the history file in append mode (starts from the end of the file to not overwrite it)
            fprintf(file,"%d %s", commandNumber + 1, input); //Prints the last user input with the corresponding number for it
            commandNumber++; //Increments the number afterward
            fclose(file); //Closes the file

            //fgets adds newline character at the end of the string, so this command overwrites it with the null character
            input[strlen(input) - 1] = '\0';

            //We parse user input into separate commands in case we need pipes
            while (1) {
                end = strstr(start, "->"); //strstr() looks for any pipe operator (->) in the user input (start) and assigns end to point at it's position
                if (end == NULL) {
                    //If end is NULL, then there is no pipe operator in the input, so only a single command
                    command[commandCount++] = start; //We assign start as the first command (index 0), and increment the commandCount to 1 AFTER the assignment
                    break;
                }
                //If -> is found, it is replaced by the null terminator (\0) to isolate the command
                *end = '\0';
                command[commandCount++] = start; //We then assign that command to the command array

                //After that we move the start pointer to point at the character that follows the pipe operator which was replaced by \0, this way we read the next command
                start = end + delim_len;
                //We go forward by one character for each space to avoid keeping whitespace in our command
                while (*start == ' ') {
                    start++;
                }
            }

            //If we only have one command, we use the interpretCommand function to execute it
            if (commandCount == 1) {
                 parseCommands(*command, commandCount);
            }
            //If we have 2 or more piped commands, we will first use the makePipes function to create the pipes before executing each command
            else {
                makePipes(command, commandCount);
            }
        }
    }
}
