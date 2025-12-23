/***************************************************************************************************************************************************************
| PROJECT NAME : MINISHELL
| AUTHOR       : SIMRANJEET NIRANKARI
| DATE         : 10/03/2025
| DESCRIPTION  : IMPLEMENTATION OF A MINI-SHELL THAT REPLICATES THE FUNCTIONALITY OF THE BASH SHELL 
|                USING LINUX KERNEL SYSTEM CALLS AND IPC MECHANISMS SUCH AS SIGNALS.
*****************************************************************************************************************************************************************/

#include "main.h"
char *external_cmd[153];
int pid;
int st;
char prompt[100] = "minishell$ ";
char input_string[100];
Slist *head = NULL;
// SIGNAL HANDLER FUNCTION
void handler(int signum)
{
    // HANDLE SIGINT
    if (signum == SIGINT)
    {
        printf("\n");
        if (pid == 0)
        {
            printf(ANSI_COLOR_GREEN "%s" ANSI_COLOR_RESET, prompt); // PRINT THE PROMPT
            fflush(stdout);
        }
    }
    // HANDLE SIGTSTP
    else if (signum == SIGTSTP)
    {

        printf("\n");
        if (pid == 0)
        {
            printf(ANSI_COLOR_GREEN "%s" ANSI_COLOR_RESET, prompt); // PRINT THE PROMPT
            // FLUSH THE OUTPUT BUFFER
            fflush(stdout);
        }

        if (pid != 0)
        {
            // INSERT THE PROCESS INTO THE LINKED LIST
            int i = insert_at_last(&head, pid, input_string);
            // PRINT THE STOPPED PROCESS INFO
            printf("\n[%d]+  Stopped           %s \n", i, input_string);
        }
    }
    // HANDLE SIGCHLD (CHILD PROCESS TERMINATED & RESOURCES WILL GET CLEARED)
    else if (signum == SIGCHLD)
    {
        // WAIT FOR THE CHILD PROCESS TO TERMINATE
        waitpid(pid, &st, WNOHANG | WUNTRACED);
    }
}
// MAIN FUNCTION
int main()
{
    // SET UP SIGNAL HANDLERS
    signal(SIGINT, handler);
    signal(SIGTSTP, handler);
    signal(SIGCHLD, handler);

    // CLEAR THE TERMINAL SCREEN
    system("clear");
    // FUNCTION CALL TO extract_external_commands(external_cmd)
    extract_external_commands(external_cmd);
    //FUNCTION CALL TO scan_input(prompt, input_string)
    scan_input(prompt, input_string);
}
