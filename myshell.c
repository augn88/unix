#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/wait.h>

#define MAX_LINE 8192
#define MAX_ARGS 128

/**
 * Išskaido komandinę eilutę į argumentų masyvą
 * naudja strtok() funkciją, kad pakeistų tarpus, \n, \t į NULL(\0) simbolius. 
 *
 */

void parse_line(char *line, char **args) {
    char *token;
    int i = 0;

    
    token = strtok(line, " \t\n\r");
    
    while (token != NULL && i < MAX_ARGS - 1) {
        args[i] = token;
        i++;
        token = strtok(NULL, " \t\n\r");
    }
    
    args[i] = NULL;
}

/**
 * Vykdo vieną komandą sukuriant naują procesą.
 * Naudoja fork() procesui klonuoti ir execv() komandai
 * vaiko procese paleisti.
 *
 * Pastaba: execv() reikalauja, kad
 * path būtų pilnas iki vykdomojo failo.
 */
void execute_command(char **args) {
    pid_t pid;

    pid = fork();
    
    if (pid == 0) {
        if (execv(args[0], args) == -1) {
            perror("execv");
            exit(EXIT_FAILURE); 
        }
    } else {

        waitpid(pid, NULL, 0);
    }
}

/**
 * Vykdo dviejų komandų konvejeri, sujungiant
 * pirmos komandos STDOUT su antros komandos STDIN.
 * Naudoja pipe() ryšiui sukurti ir fork() kiekvienai
 * komandai paleisti atskirame vaiko procese.
 * dup2() naudojamas standartiniams srautams peradresuoti.
 *
 * Pastaba: execv() reikalauja, kad cmd1_args[0] ir cmd2_args[0]
 * būtų pilni path iki vykdomųjų failų.
 */
void execute_pipe(char **cmd1_args, char **cmd2_args) {
    int pipefd[2]; //pipefd[1] - rašymas, pipefd[0] - skaitymas  
    pid_t pid1, pid2;

    if (pipe(pipefd) < 0) {
        perror("pipe");
        return;
    }

    pid1 = fork();
    if (pid1 < 0) {
        perror("fork");
        return;
    }

    if (pid1 == 0) {
        close(pipefd[0]); 
		
        dup2(pipefd[1], STDOUT_FILENO);

        close(pipefd[1]); 

        if (execv(cmd1_args[0], cmd1_args) == -1) {
            perror("execv cmd1");
            exit(EXIT_FAILURE);
        }
    }

    pid2 = fork();
    if (pid2 < 0) {
        perror("fork");
        return;
    }

    if (pid2 == 0) {
        close(pipefd[1]); 

        dup2(pipefd[0], STDIN_FILENO); 
        
        close(pipefd[0]); 

        if (execv(cmd2_args[0], cmd2_args) == -1) {
            perror("execv cmd2");
            exit(EXIT_FAILURE);
        }
    }

    close(pipefd[0]);
    close(pipefd[1]);

    waitpid(pid1, NULL, 0);
    waitpid(pid2, NULL, 0);
}

int main() {
    char line[MAX_LINE];
    char *args[MAX_ARGS];
    char *cmd1_args[MAX_ARGS];
    char *cmd2_args[MAX_ARGS];
    char *pipe_pos;

    while (1) {
        printf("minishell> ");
        fflush(stdout); 

        if (fgets(line, MAX_LINE, stdin) == NULL) {
            printf("\n"); 
            break; 
        }


        if (strncmp(line, "exit", 4) == 0) {
            break; 
        }

        
        //konvejerio simbolis |
        pipe_pos = strchr(line, '|');

        if (pipe_pos != NULL) {
			//konvejerio komanda
            *pipe_pos = '\0';
            char *cmd1_line = line;
            char *cmd2_line = pipe_pos + 1;

            parse_line(cmd1_line, cmd1_args);
            parse_line(cmd2_line, cmd2_args);

            if (cmd1_args[0] == NULL || cmd2_args[0] == NULL) {
                fprintf(stderr, "neteisinga konvejerio komanda\n");
                continue;
            }

            execute_pipe(cmd1_args, cmd2_args);

        } else {
            // paprata komanda
            parse_line(line, args);

            if (args[0] == NULL) {
                continue; 
            }

            execute_command(args);
        }
    }

    return 0;
}