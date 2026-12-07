// François-Gabriel Sourbé
// Gaëtan Rémond

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <wait.h>
#include <time.h>

#define FAIL -1
#define MAX_LEN 512
#define CHILD_PID 0
#define EXIT_SIGNAL 1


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
    // buffer[nb_read]==0 -> no char was read
    // buffer[nb_read-1]!='\n' -> the user's '\n' was after MAX_LEN
    // In both cases we need a propper '\0' to end the string
    else{
        buffer[nb_read]='\0';
    }
}

/*
Creates a child process to execute given command.
Stores process status and measured exectution time into given pointers
*/
void exe_command(char* command, int* status, int* chrono){

    struct timespec start, stop;
    if(clock_gettime(CLOCK_MONOTONIC, &start)==FAIL){
        perror("Error strating chronometer");
        exit(EXIT_FAILURE);
    };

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
        if(wait(status)==FAIL){
            perror("Error waiting child process");
            exit(EXIT_FAILURE);
        }
        if(clock_gettime(CLOCK_MONOTONIC, &stop)){
            perror("Error stopping chrnometer");
            exit(EXIT_FAILURE);
        }
        // converting the second counter into milisecond
        // as well as the nanoseconds "after the coma" (as timer in ns = tv_sec * 1e9 + tv_nsec)
        *chrono=(stop.tv_sec-start.tv_sec)*1e3 + (stop.tv_nsec-start.tv_nsec)/1e6;
    }
}

/*
Compares given command with "\0" (check for empty input meaning Ctrl+d) and "exit"
Returns EXIT_SIGNAL (defined as 1) if one of them is found, 0 else
*/
int find_exit(char* command){
    if(strncmp("\0", command, MAX_LEN)==0 || strncmp("exit", command, MAX_LEN)==0){
        return EXIT_SIGNAL;
    }
    else{
        return 0;
    }
}


/*
Displays command invite "enseash % "
Takes status from last executed command as argument to display the exit or signal value returned
*/
void cmd_invite(int status, int chrono){

    // creating an empty string to add custom invite
    // depending of presence of signal/error in last command
    char* invite = malloc(sizeof(char)*MAX_LEN);

    if(WIFEXITED(status)){
        snprintf(invite, MAX_LEN, "enseash [exit:%d|%dms] %% ", WEXITSTATUS(status), chrono);
    }
    else if(WIFSIGNALED(status)){
        snprintf(invite, MAX_LEN, "enseash [exit:%d|%dms] %% ", WTERMSIG(status), chrono);
    }
    else{
        snprintf(invite, MAX_LEN, "enseash %% ");
    }
    
    my_print(invite);
}



/*
Creates a 2D array of character (square length MAX_LEN)
*/
char** string_list(){
    char** matrix=malloc(sizeof(char*)*MAX_LEN);
    for(int i=0; i<MAX_LEN; i++){
        matrix[i]=mallox(sizeof(char)*MAX_LEN);
    }
    return matrix;
}
/*
Frees a 2D char array
*/
void free_string_list(char** matrix){
    for(int i=0; i<MAX_LEN; i++){
        free(matrix[i]);
    }
    free(matrix);
}



int main(){

    my_print("Bienvenue dans le Shell ENSEA.\n");
    my_print("Pour quitter, tapez 'exit'.\n");

    char* buffer = malloc(sizeof(char)*MAX_LEN);
    char** arg_list = string_list();

    int last_status, last_chrono;

    my_print("enseash % ");
    //REPL
    while(1){
        get_command(buffer);
        if(find_exit(buffer)){
            my_print("Bye bye...\n");
            break;
        }
        exe_command(buffer, &last_status, &last_chrono);
        cmd_invite(last_status, last_chrono);
    }

    free(buffer);
    free_string_list(arg_list);
    return EXIT_SUCCESS;
}