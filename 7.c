// François-Gabriel Sourbé
// Gaëtan Rémond

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <wait.h>
#include <time.h>
#include <fcntl.h>

#define FAIL -1
#define MAX_LEN 512
#define CHILD_PID 0
#define EXIT_SIGNAL 1
#define RW_PERMS 0664

int exit_flag = 0;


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
void get_command(char* buffer, char** arg_list){

    ssize_t nb_read = read(STDOUT_FILENO, buffer, MAX_LEN);
    
    if(nb_read < 0){
        perror("Error when reading");
        exit(EXIT_FAILURE);
    }

    else if(nb_read == 0){ // implies EOF (Ctrl+d)
        exit_flag = EXIT_SIGNAL;
    }
    else{

        int nb_arg=0;
        int letter_in_arg=0;

        // restore null slot from previous iteration
        static int null_idx=-1;
        static char* saved_slot=NULL;
        if(null_idx!=-1){
            arg_list[null_idx] = saved_slot;
        }

        for(int i=0; i<nb_read; i++){
            if(buffer[i]==' '){ // space => write next argument
                arg_list[nb_arg][letter_in_arg]='\0';
                nb_arg++;
                letter_in_arg=0;
            }
            else if(buffer[i]=='\n'){
                arg_list[nb_arg][letter_in_arg]='\0';
                nb_arg++;
                null_idx = nb_arg;
                saved_slot = arg_list[null_idx];
                arg_list[nb_arg]=(char*)NULL;
            }
            else{
                arg_list[nb_arg][letter_in_arg] = buffer[i];
                letter_in_arg++;
            }
        }
    }
}




/*
Redirects target_fd to the file and removes the
redirection operator and filename from arg_list.
The i argument corresponds to the index of the 
redirection operator
*/
void redirect(char** arg_list, int i, int target, int flags, mode_t mode){
    int file = open(arg_list[i+1], flags, mode);
    if(file == FAIL){
        perror("Error opening file");
        exit(EXIT_FAILURE);
    }
    if(dup2(file, target) == FAIL){
        perror("Error with redirection");
        close(file);
        exit(EXIT_FAILURE);
    }
    close(file);

    int j = i;
    while(arg_list[j + 2] != NULL){
        arg_list[j] = arg_list[j + 2];
        j++;
    }
    arg_list[j] = NULL;
}

/*
Handles '<' and '>' redirections in arg_list for the current process
*/
void find_redirect(char** arg_list){
    for(int i = 0; arg_list[i] != NULL; i++){
        if(strcmp(arg_list[i], "<") == 0){
            redirect(arg_list, i, STDIN_FILENO, O_RDONLY, 0);
        }
        else if(strcmp(arg_list[i], ">") == 0){
            redirect(arg_list, i, STDOUT_FILENO, O_WRONLY | O_CREAT | O_TRUNC, RW_PERMS);
        }
    }
}

/*
Creates a child process to execute given command.
Stores process status and measured exectution time into given pointers
*/
void exe_command(char** arg_list, int* status, int* chrono){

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
        find_redirect(arg_list);
        execvp(arg_list[0], arg_list);
        // execvp goes back to the original programm only if there is an error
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
void find_exit(char** arg_list){
    if(strncmp("exit", arg_list[0], MAX_LEN)==0){
        exit_flag = EXIT_SIGNAL;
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
        matrix[i]=malloc(sizeof(char)*MAX_LEN);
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
        get_command(buffer, arg_list);
        find_exit(arg_list);
        if(exit_flag){
            my_print("Bye bye...\n");
            break;
        }
        exe_command(arg_list, &last_status, &last_chrono);
        cmd_invite(last_status, last_chrono);
    }

    free(buffer);
    free_string_list(arg_list);
    return EXIT_SUCCESS;
}