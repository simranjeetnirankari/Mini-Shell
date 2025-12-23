#include "main.h"
extern char *external_cmd[153];
extern int pid, st;
extern char prompt[100];
extern char input_string[100];
extern Slist *head;
char b_fg[20];
// FUNCTION TO SCAN AND PROCESS USER INPUT
void scan_input(char *prompt, char *input_string)
{
    // SUPER LOOP TO KEEP THE SHELL RUNNING
    while (1)
    {
        // PRINTING THE PROMPT
        input_string[0] = '0';// INITIALIZE INPUT STRING
        printf(ANSI_COLOR_GREEN "%s" ANSI_COLOR_RESET, prompt); // PRINT THE PROMPT
        fflush(stdout); // FLUSH THE OUTPUT BUFFER
        // READ THE INPUT STRING FROM THE USER
        scanf("%[^\n]", input_string); // READ UNTIL NEWLINE
        __fpurge(stdin); // CLEAR THE INPUT BUFFER
        // IF INPUT IS EMPTY, CONTINUE
        if(input_string[0] == '0') 
        {
            continue;
        }
        // CHECK IF THE INPUT IS A PROMPT CHANGE COMMAND (PS1=)
        char cmd[5] = "PS1=";
        int i, j = 0, flag = 0;
        // CHECKING IF INPUT STRING IS VALID OR NOT
        for (i = 0; i < 4; i++)
        {
            if (cmd[i] != input_string[i])
            {
                flag = 1;
                break;
            }
        }
        // CHECK IF INPUT_STRING HAVING SPACE
        if (flag == 0)
        {
            if (input_string[i] != ' ')
            {
                // STORING THE NEW PROMPT
                while (input_string[i] != '\0')
                {
                    prompt[j++] = input_string[i++];
                }
                prompt[j] = '\0';
                continue;
            }
        }
        // EXTRACT THE COMMAND FROM THE INPUT STRING
        char *command = get_command(input_string);
        // CHECK IF THE COMMAND IS BUILTIN OR EXTERNAL
        int ret = check_command_type(command);
        // IF THE COMMAND IS EXTERNAL
        if (ret == EXTERNAL)
        {
            pid = fork(); // CREATE A CHILD PROCESS
            // SWITCH BASED ON THE RETURN VALUE OF fork()
            switch (pid)
            {
                case -1: 
                {       // ERROR HANDLING FOR FORK FAILURE
                    perror(""); // PRINT ERROR MESSAGE
                    break;
                }
                case 0: // CHILD PROCESS
                {
                    // RESET SIGNAL HANDLERS
                    signal(SIGINT, SIG_DFL);
                    signal(SIGTSTP, SIG_DFL);
                    //FUNCTION CALL TO execute_external_commands(input_string);
                    execute_external_commands(input_string);
                    // EXIT THE CHILD PROCESS
                    exit(0);
                    return;
                }
                default: // PARENT PROCESS
                {
                    // WAIT FOR THE CHILD PROCESS TO FINISH
                    waitpid(pid, &st, WUNTRACED);
                    pid = 0;
                }
            }
        }
        // IF THE COMMAND IS BUILTIN
        else if (ret == BUILTIN)
        {
            // EXECUTE THE BUILTIN COMMAND
            execute_internal_commands(input_string);
        }
        // IF THE COMMAND IS NOT FOUND
        else
        {
            // PRINT ERROR MESSAGE
            printf("%s: command not found\n", input_string);
        }
    }
}

// FUNCTION TO EXTRACT THE COMMAND FROM THE INPUT STRING
char *get_command(char *input_string)
{
    // ALLOCATE MEMORY FOR THE COMMAND
    char *string = malloc(strlen(input_string) + 1);
    // CHECK FOR MEMORY ALLOCATION FAILURE
    if (!string)
    {
        return NULL;
    }
    // strncpy(string, input_string, len);
    int i = 0;
    // COPY UNTIL SPACE OR END OF STRING
    while (input_string[i] != ' ' && input_string[i] != '\0')
    {
        string[i] = input_string[i];
        i++;
    }
    string[i] = '\0';
    return string;
}
// FUNCTION TO EXTRACT EXTERNAL COMMANDS FROM A FILE
void extract_external_commands(char **external_commands)
{

    int fd;
    // OPEN THE FILE
    fd = open("external_cmd.txt", O_RDONLY);
    // CHECK FOR FILE OPEN FAILURE
    if (fd == -1)
    {
        perror("");
        return;
    }

    char ch, buffer[50];
    int i = 0, j = 0;
    // READ THE FILE CHARACTER BY CHARACTER
    while (read(fd, &ch, 1) != 0)
    {
         // IF NOT A NEWLINE, STORE IN BUFFER
        if (ch != '\n')
        {
            buffer[i] = ch;
            i++;
        }
        // IF NEWLINE, STORE THE COMMAND IN EXTERNAL_COMMANDS    
        else
        {
            buffer[i - 1] = '\0';
            // ALLOCATE MEMORY FOR THE COMMAND
            external_commands[j] = malloc(strlen(buffer) + 1);
            strcpy(external_commands[j], buffer);// COPY THE COMMAND
            j++;
            i = 0; // RESET BUFFER INDEX
        }
    }
    external_commands[j] = NULL;
}

// FUNCTION TO CHECK IF A COMMAND IS BUILTIN OR EXTERNAL
int check_command_type(char *command)
{
    // List of builtin commands

    char *builtins[] = {"echo", "printf", "read", "cd", "pwd", "pushd", "popd", "dirs", "let", "eval",
                        "set", "unset", "export", "declare", "typeset", "readonly", "getopts", "source",
                        "exit", "exec", "shopt", "caller", "true", "type", "hash", "bind", "help", "fg", "bg", "jobs", NULL};
    int i = 0;
     // CHECK IF THE COMMAND IS IN THE BUILTINS LIST
    while (builtins[i] != NULL)
    {
        if (strcmp(builtins[i], command) == 0)
        {
            free(command);  // FREE THE COMMAND STRING
            return BUILTIN; // RETURN BUILTIN TYPE
        }
        i++;
    }
    i = 0;
    // CHECK IF THE COMMAND IS IN THE EXTERNAL_COMMANDS LIST
    while (external_cmd[i] != NULL)
    {
        if (strcmp(external_cmd[i], command) == 0)
        {
            free(command);   // FREE THE COMMAND STRING
            return EXTERNAL; // RETURN EXTERNAL TYPE
        }
        i++;
    }
    free(command);     // FREE THE COMMAND STRING
    return NO_COMMAND; // RETURN NO_COMMAND TYPE
}

// FUNCTION TO EXECUTE EXTERNAL COMMANDS
void execute_external_commands(char *input_string)
{
    // ARRAY TO STORE COMMAND ARGUMENTS
    char *argv[20];

    int i = 0;
    // TOKENIZE THE INPUT STRING
    char *token = strtok(input_string, " ");
    // STORE EACH TOKEN IN ARGV
    while (token != NULL)
    {
        argv[i] = malloc(strlen(token) + 1);  // ALLOCATE MEMORY FOR THE TOKEN
        strcpy(argv[i], token);  // COPY THE TOKEN
        token = strtok(NULL, " ");  // GET THE NEXT TOKEN
        i++;
    }

    argv[i] = NULL;

    int m = 0, p_flag = 0;
    // CHECK FOR PIPES IN THE COMMAND
    while (argv[m] != NULL)
    {
        if (strcmp(argv[m], "|") == 0)
        {
            p_flag = 1; // SET PIPE FLAG
            n_pipe(i - 1, argv); // HANDLE PIPES
            break;
        }
        m++;
    }
    // EXECUTE THE COMMAND USING execvp

    if (p_flag == 0)// IF NO PIPES, EXECUTE THE COMMAND
    {
        execvp(argv[0], argv); // EXECUTE THE COMMAND
    }
}

// FUNCTION TO EXECUTE BUILTIN COMMANDS
void execute_internal_commands(char *input_string)
{
     // EXIT COMMAND
    if (strcmp(input_string, "exit") == 0)
    {
        exit(0);  // EXIT THE SHELL
    }
    // PWD COMMAND
    else if (strcmp(input_string, "pwd") == 0)
    {
        char buffer[256];
        getcwd(buffer, sizeof(buffer)); // GET CURRENT WORKING DIRECTORY
        printf("%s\n", buffer); // PRINT THE DIRECTORY
    }
    else if (strstr(input_string, "cd") != NULL)  // CD COMMAND
    {
        int j = 0, i = 3;

        char path[150];
         // EXTRACT THE PATH
        while (input_string[i] != '\0')
        {
            path[j++] = input_string[i++];
        }
        path[j] = '\0'; // NULL-TERMINATE THE PATH
        chdir(input_string + 3); // CHANGE DIRECTORY
    }
    else if (strstr(input_string, "echo") != NULL) // ECHO COMMAND
    {
        echo(input_string, st);  // HANDLE ECHO COMMAND
    }
    // FG COMMAND
    else if (strcmp(input_string, "fg") == 0)
    {
        // IF THERE ARE NO BACKGROUND PROCESSES
        if(head == NULL)
        {
            printf("fg: current: no such job\n");
        }
        // IF THERE ARE BACKGROUND PROCESSES
        else 
        {
            Slist *temp = head;
             // FIND THE LAST PROCESS
            while (temp->link != NULL)
            {
                temp = temp->link;
            }
            // PRINT THE COMMAND
            printf("%s\n", temp->command);
            strcpy(b_fg, temp->command);
            sl_delete_last(&head);  // REMOVE THE PROCESS FROM THE LIST

            pid = 1;
            kill(temp->pid_s, SIGCONT);   // CONTINUE THE PROCESS
            waitpid(temp->pid_s, &st, WUNTRACED);  // WAIT FOR THE PROCESS
            pid = 0;
            
        }
    }
    // BG COMMAND
    else if (strcmp(input_string, "bg") == 0)
    {
        int i = 0;
        // IF THERE ARE NO BACKGROUND PROCESSES
        if(head == NULL)
        {
            printf("bg: current: no such job\n");
        }
         // IF THERE ARE BACKGROUND PROCESSES
        else
        {
            Slist *temp = head;
             // FIND THE LAST PROCESS
            while (temp->link != NULL)
            {
                i++;
                temp = temp->link;
            }
            i++;
             // PRINT THE COMMAND
            printf("[%d]+  %s &\n",i, temp->command);
             // CONTINUE THE PROCESS
            kill(temp->pid_s, SIGCONT);
            // REMOVE THE PROCESS FROM THE LIST
            sl_delete_last(&head);
        }
    }
     // JOBS COMMAND
    else if (strcmp(input_string, "jobs") == 0)
    {
        // PRINT THE LIST OF BACKGROUND PROCESSES
        print_list(head);
    }
}

// FUNCTION TO HANDLE ECHO COMMAND
void echo(char *input_string, int status)
{
    if (strstr(input_string, "$?") != NULL)   // PRINT EXIT STATUS
    {
        printf("%d\n", WEXITSTATUS(st));
    }
    else if (strstr(input_string, "$$") != NULL)   // PRINT PROCESS ID
    {
        printf("%d\n", getpid());
    }
    else if (strstr(input_string, "$SHELL") != NULL)   // PRINT SHELL PATH
    {
        char *env;
        env = getenv("SHELL");
        printf("%s\n", env);
    }
}

// FUNCTION TO HANDLE PIPES
int n_pipe(int ac, char *av[])
{

    int i = 0, k = 0, j = 0;
    int p_indx = 0, p_count = 0;
    int indx[ac];
    indx[j++] = 0;
    // LOOP TO FIND PIPES AND SPLIT COMMANDS
    while (k < ac)
    {
        // CHECK IF THE CURRENT TOKEN IS A PIPE ("|")
        if (strcmp(av[i], "|") == 0)
        {
            indx[j++] = i + 1;  // STORE THE INDEX OF THE NEXT COMMAND
            av[i] = NULL;   // REPLACE THE PIPE WITH NULL TO SPLIT THE COMMANDS
            p_count++;   // INCREMENT THE PIPE COUNT
        }
        i++; // MOVE TO THE NEXT TOKEN
        k++; // INCREMENT THE LOOP COUNTER
    }

    int fd[2];  // FILE DESCRIPTORS FOR THE PIPE
    // LOOP TO HANDLE EACH COMMAND IN THE PIPELINE
    for (i = 0; i <= p_count; i++)
    {
        int pid, st;  // PROCESS ID AND STATUS
          // CREATE A PIPE FOR ALL COMMANDS EXCEPT THE LAST ONE
        if (i != p_count)
        {
            // CREATE A PIPE
            st = pipe(fd);   
            // CHECK FOR PIPE CREATION FAILURE
            if (st == -1)
            {
                perror("");
                return -1;
            }
        }
        // FORK A CHILD PROCESS
        pid = fork();
        switch (pid)
        {
        case -1:
            perror("");
            return -1;
        // CHILD PROCESS
        case 0:
        // IF NOT THE LAST COMMAND
            if (i != p_count)
            {
                // CLOSE THE READ END OF THE PIPE
                close(fd[0]);
                dup2(fd[1], 1);  // REDIRECT STDOUT TO THE WRITE END OF THE PIPE
            }
            // EXECUTE THE COMMAND USING execvp
            execvp(av[indx[i]], av + indx[i]);
            exit(0);  // TERMINATE THE CHILD PROCESS IF execvp FAILS
        // PARENT PROCESS
        default:
            if (i != p_count)
            {
                close(fd[1]); // CLOSE THE WRITE END OF THE PIPE
                dup2(fd[0], 0); // REDIRECT STDIN TO THE READ END OF THE PIPE
                close(fd[0]); // CLOSE THE READ END OF THE PIPE
            }
        }
    }
    // PARENT PROCESS WAITS FOR ALL CHILD PROCESS TO FINISH
    for (i = 0; i < p_count; i++)
    {
        wait(NULL);  // WAIT FOR EACH CHILD PROCESS
    }
}



// FUNCTION TO INSERT A NODE AT THE END OF THE LINKED LIST
int insert_at_last(Slist **head, int pid, char *command)
{
    int i = 1;
    // ALLOCATING THE MEMORY
    Slist *new = malloc(sizeof(Slist));

    // VALIDATING THE MEMORY
    if (new == NULL)
    {
        return -1;
    }
    // UPDATE THE DATA PART AND THE LINK PART
    if(strcmp(input_string,"fg") == 0)
    {
        strcpy(new->command, b_fg);
    }
    else
    {
        strcpy(new->command, command);
    }
    
    new->pid_s = pid;
    new->link = NULL; // NEW(/LAST) NODE POINTING TO THE NULL

    // CHECKS IF LIST IS EMPTY
    if (*head == NULL)
    {
        *head = new;
        return 1;
    }

    // TEMPORARY VARIABLE TO TRAVERSE THE LIST
    Slist *temp = *head;

    // TRAVERSING TILL NULL
    while (temp->link != NULL)
    {
        i++;
        temp = temp->link;
    }
    i++;
    // UPDATE TEMP WITH NEW SO THAT IT IS POINTING TO NEW NODE
    temp->link = new;

    return i;
}

// FUNCTION TO DELETE THE LAST NODE IN THE LINKED LIST
int sl_delete_last(Slist **head)
{
    // TEMPORARY VARIABLES TO TRAVERSE THE LIST
    // STORES THE HEAD ADDRESS IN THE TEMPORARY VARIABLES
    Slist *temp = *head;
    Slist *p_temp = *head;
    // CHECKS IF LIST IS EMPTY
    if (*head == NULL)
    {
        return -1;
    }
    // CHECKS IF LIST IS HAVING SINGLE NODE
    if ((*head)->link == NULL)
    {
        free(*head);
        *head = NULL;
    }
    // IF LIST IS HAVING MULTIPLE NODE
    else
    {
        // TRAVERSE TILL LAST
        while (temp->link != NULL)
        {
            p_temp = temp;     // STORES THE TEMP ADDRESS IN P_TEMP
            temp = temp->link; // STORES THE ADDRESS OF NEXT NODE
        }
        p_temp->link = NULL; // STORES NULL(/TEMP->LINK) TO THE SECOND LAST NODE
        // FREE THE MEMORY ALLOCATED IN THE LAST NODE
        free(temp);
    }
    return 0;
}

// FUNCTION TO PRINT THE LINKED LIST
void print_list(Slist *head)
{
    int i = 0;
    // PRINTING THE LIST ELEMENTS
    while (head)
    {
        i++;
        printf("[%d]  Stopped           %s \n", i, head->command);
        head = head->link;
    }
}