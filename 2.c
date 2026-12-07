// François-Gabriel Sourbé
// Gaëtan Rémond

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <wait.h>

#define FAIL -1
#define MAX_LEN 512
#define CHILD_PID 0


/*
Write a given string in STDOUT_FILENO
*/
void my_print(char* message){
    // Directly using the return value of write() to check if failed
    if(write(STDOUT_FILENO, message, strlen(message)) == FAIL){
        perror("Error in my_print");
        exit(EXIT_FAILURE);
    }
}


/*
Turns any user input entered after prompt into a usable string
*/
void get_command(char* buffer){

    ssize_t nb_read = read(STDOUT_FILENO, buffer, MAX_LEN);

    if(nb_read < 0){
        perror("Error when reading");
        exit(EXIT_FAILURE);
    }

    else if(nb_read>0 && buffer[nb_read-1]=='\n'){
        buffer[nb_read-1]='\0';
    }
    // nb_read-1 is the index of last char read
    // nb_read==0 -> no char was read
    // buffer[nb_read-1]!='\n' -> last char read wasn't '\n' -> the user's '\n' was after MAX_LEN
    // In both cases we need a propper '\0' to end the string
    else{
        buffer[nb_read]='\0';
    }
}

/*
Creates a child process to execute given command
*/
void exe_command(char* command){

    pid_t pid = fork();

    if(pid==FAIL){
        perror("Error when creating process");
        exit(EXIT_FAILURE);
    }

    else if(pid==CHILD_PID){
        execlp(command, command, (char*) NULL);
        // execlp goes back to the original programm only if there is an error
        perror("Error when executing command");
        exit(EXIT_FAILURE);
    }
    else{
        // Parent process waits for child to end correctly, else fails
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
    char* buffer = malloc(sizeof(char)*MAX_LEN); 
    //REPL
    while(1){
        my_print("enseash % ");
        get_command(buffer);
        exe_command(buffer);
    }
    
    return EXIT_SUCCESS;
}