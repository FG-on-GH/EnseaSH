#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <wait.h>

#define FAIL -1
#define MAX_LEN 512
#define CHILD_PID 0

void my_print(char* message){
    // Directly using the return value of write() to check if failed
    if(write(STDOUT_FILENO, message, strlen(message)) == FAIL){
        perror("Error in my_print");
        exit(EXIT_FAILURE);
    }
}

void get_command(char* buffer){
    ssize_t nb_read = read(STDOUT_FILENO, buffer, MAX_LEN);
    if(nb_read < 0){
        perror("Error when reading");
        exit(EXIT_FAILURE);
    }
    else if(nb_read>0 && buffer[nb_read-1]=='\n'){
        buffer[nb_read-1]='\0';
    }
    else{
        buffer[nb_read]='\0';
    }
}

void exe_command(char* command){
    pid_t pid = fork();
    if(pid==FAIL){
        perror("Error when creating process");
        exit(EXIT_FAILURE);
    }
    else if(pid==CHILD_PID){
        execlp(command, command, (char*) NULL);
        // execlp goes back to the original programm only if there is an error
        perror("Error xhen executing command");
        exit(EXIT_FAILURE);
    }
    else{
        // Parent process, waits forked child to end correctly, else fails
        int status;
        if(wait(&status)==FAIL){
            perror("Error waiting child process");
            exit(EXIT_FAILURE);
        }
    }
}

int main(){
    my_print("Bienvenue dans le Shell ENSEA.\n");
    my_print("Pour quitter, tapez 'exit'.\n");

    //REPL
    while(1){
        char* buffer = malloc(sizeof(char)*MAX_LEN);
        my_print("enseash % ");
        get_command(buffer);
        exe_command(buffer);
    }
    
    return EXIT_SUCCESS;
}