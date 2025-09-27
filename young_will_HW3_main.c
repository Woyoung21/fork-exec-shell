/**************************************************************
* Class::  CSC-415-01 Fall 2025
* Name:: Will Young
* Student ID::924230057
* GitHub Name::Woyoung21
* Project:: Assignment 3 – Simple Shell
*
* File:: will_young_HW3_main.c
*
* Description:: This assignment involved creating a program in C
*   that is a simple shell running on top of the built in CLI for
*   Linux. This shell will need to support standard commands and 
*   their arguments but does not need to provide the support
*   for the cd command. The goal of this assignment is to better
*   understand processes while becoming familiar with the fork(),
*   execvp() and waitpid() family of functions. In addition, we will
*   be adding logic for error handling, bringing in user input,
*   breaking up that input, working with EOF delineators and 
    redirections of input to support piping.
*
**************************************************************/
#include <stdio.h> //for printf
#include <unistd.h> //for execvp fork
#include <sys/types.h> //for pid_t 
#include <string.h> //for strtok
#include <stdlib.h> //for malloc
#include <sys/wait.h> //for waitpid


#define MAX_BUFF 91
#define MIN_ARG (MAX_BUFF/2 +1)

int main(int argc, char *argv[]) {

    char buffer[MAX_BUFF];
    int isExecuting = 1;
    char **cliArgs = malloc(MIN_ARG * sizeof *cliArgs);
    char *command[MIN_ARG], *shellVar;
    

    //Execute loop
    while (isExecuting) {

        //check for arguments to set prompt variable
        //otherwise use default
        if (argc > 1) {

            shellVar = argv[1];
        }
        else {

            shellVar = ">";
        }

        printf("%s", shellVar);

        //create error handling if buf is empty or eof is reached
        //while reading from stdin
        char *retVal = fgets(buffer, MAX_BUFF, stdin);

        if (retVal == NULL){

            //error encounterd, print message and exit
            if (ferror(stdin)){

                printf("There was an error with your input.\n");
                exit(-1);
            }
            //end of file reached, exit "gracefully"
            else if (feof(stdin)) {

                printf("\n");
                isExecuting = 0;
            }
        }
        //process commands
        else {

            char *pipeBuf = strtok(buffer, "|");
            int numCommands = 0;

            //split input by "|"
            while(pipeBuf != NULL) {

                command[numCommands] = pipeBuf;

                //printf("Contents of command: %s\n", command);
                numCommands++;

                pipeBuf = strtok(NULL, "|");
                //printf("Contents of command after strtok: %s\n", command);
            }

            //check for exit, if present, exit gracefully
            if (numCommands > 0) {

                char initCmd[MAX_BUFF];
                strcpy(initCmd, command[0]);
                char *temp = strtok(initCmd, " \t\r\n");
                if (temp != NULL && strcmp(temp, "exit") == 0) {

                    isExecuting = 0;
                    continue;
                }
            }
            

            int stdInput = STDIN_FILENO;
            pid_t childPIDs[numCommands];

            //loop through each command in the pipe
            //chain
            for (int i = 0; i < numCommands; i++) {

                char commandCpy[MAX_BUFF];
                strcpy(commandCpy, command[i]);
                char *argTok = strtok(commandCpy, " \t\r\n");
                int index = 0;

                //reset cliArgs[]
                for (int k = 0; k < MIN_ARG; k++) {

                    cliArgs[k] = NULL;
                }

                //parse into arguments
                while (argTok != NULL) {

                    cliArgs[index] = argTok;
                    argTok = strtok(NULL, " \t\r\n");
                    index++;
                }

                //check for empty line
                if (cliArgs[0] == NULL) {

                    printf("Didn't enter a command\n");
                    continue;
                }

                int pipeComm[2];

                //check for pipe() error
                if (i < numCommands -1) {

                    if (pipe(pipeComm) == -1) {

                        printf("Pipe failed, exiting...");
                        exit(-1);
                    }
                }

                //begin fork()
                //printf("Beginning fork() process.\n");
                pid_t childPID = fork();

                //check for fork error
                if (childPID == -1) {

                    printf("Fatal error with for, exiting...");
                    exit(-2);
                }

                //check if child process
                else if (childPID == 0) {

                    //if input is not stdInput, redirect stdInput
                    //to be the read end of prev pipe, then close
                    //stdInput
                    if(stdInput != STDIN_FILENO) {

                        dup2(stdInput, STDIN_FILENO);
                        close(stdInput);
                    }

                    //if command isn't the last, close read end,
                    //redirect stdInput to be the write end of 
                    //the new pipe, then close write end
                    if (i < numCommands - 1) {

                        close(pipeComm[0]);
                        dup2(pipeComm[1], STDOUT_FILENO);
                        close(pipeComm[1]);
                    }

                    //call to execute command and sacrifice
                    //child process
                    execvp(cliArgs[0], cliArgs);
                }

                //parent
                else {

                    //save childPID to use in waitpid()
                    childPIDs[i] = childPID;

                    //if prev command was a pipe, close
                    //read end
                    if (stdInput != STDIN_FILENO) {

                        close(stdInput);
                    }

                    //if command isn't the last, close write
                    //end, save read end to be stdInput for
                    //next command
                    if (i < numCommands -1) {

                        close(pipeComm[1]);
                        stdInput = pipeComm[0];
                    }
                }
            }

            //debug
            //sleep(5);

            //parent waits for all child process in pipeline
            //to finish
            for (int j = 0; j < numCommands; j++) {

                int childStatus = 0;
                waitpid(childPIDs[j], &childStatus, 0);

                //if child exited properly, print exit code and childPID
                if (WIFEXITED(childStatus)) {

                    printf("Child PID is: %d and the return value was: %d\n", childPIDs[j], WEXITSTATUS(childStatus));
                }

            }

        }     
    }

    //free memory and don't leave orphaned pointers
    free(cliArgs);
    cliArgs = NULL;

    return 0;
}