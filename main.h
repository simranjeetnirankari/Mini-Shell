#ifndef MAIN_H
#define MAIN_H

//HEADER FILES INCLUDED
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stdio_ext.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <signal.h>
#include <sys/wait.h>
 
//MACROS DEFINED
#define BUILTIN		1
#define EXTERNAL	2
#define NO_COMMAND  3
#define COMMAND_SIZE 25

#define ANSI_COLOR_GREEN   "\x1b[32m"
#define ANSI_COLOR_RESET   "\x1b[0m"

//STRUCTURE FOR STORING THE COMMAND
typedef struct node
{
	char command[100];
    int pid_s;
	struct node *link;
}Slist;


//FUNCTION PROTOTYPES FOR ALL THE FUNCTIONS USED 
void scan_input(char *prompt, char *input_string);
char *get_command(char *input_string);
int check_command_type(char *command);
void echo(char *input_string, int status);
void execute_internal_commands(char *input_string);
void execute_external_commands(char *input_string);
int n_pipe(int ac, char *av[]);
void handler(int signum);
void extract_external_commands(char **external_commands);
int insert_at_last(Slist **head,int pid, char *command);
int sl_delete_last(Slist **head);
void print_list(Slist *head);

#endif