#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>

#define MAX_CMD_LEN 256
#define MAX_ARGS 32

pid_t bg_processes[5];
int bg_count = 0;
pid_t last_child_pid = 0;

void clean_finished_processes();

void parse_command(char *input, char **args, int *background)
{
    int i = 0;
    *background = 0;
    char *token = strtok(input, " ");
    while (token != NULL && i < MAX_ARGS - 1)
    {
        args[i++] = token;
        token = strtok(NULL, " ");
    }
    args[i] = NULL;
    if (i > 0 && strcmp(args[i - 1], "&") == 0)
    {
        *background = 1;
        args[i - 1] = NULL;
    }
}

void execute_command(char **args, int background)
{
    if (args == NULL)
        return;

    pid_t pid = fork();
    if (pid == -1)
    {
        perror("Erro no fork");
        return;
    }
    if (pid == 0)
    {
        if (execvp(*args, args) == -1)
        {
            perror("Erro no execvp");
            exit(EXIT_FAILURE);
        }
    }
    else
    {
        last_child_pid = pid;
        if (background)
        {
            if (bg_count < 10)
            {
                bg_processes[bg_count++] = pid;
                printf("[%d] %d\n", bg_count, pid);
            }
            else
            {
                printf("Limite de processos em background atingido.\n");
            }
        }
        else
        {
            int status;
            waitpid(pid, &status, 0);
        }
    }
}

int is_internal_command(char **args)
{
    if (args == NULL)
        return 0;

    if (strcmp(*args, "exit") == 0 ||
        strcmp(*args, "pid") == 0 ||
        strcmp(*args, "jobs") == 0 ||
        strcmp(*args, "wait") == 0)
    {
        return 1;
    }
    return 0;
}

void handle_internal_command(char **args)
{
    if (strcmp(*args, "exit") == 0)
    {
        printf("Shell encerrado!\n");
        exit(0);
    }
    else if (strcmp(*args, "pid") == 0)
    {
        printf("PID do mini-shell: %d\n", getpid());
        if (last_child_pid != 0)
        {
            printf("PID do último processo filho: %d\n", last_child_pid);
        }
        else
        {
            printf("Nenhum processo filho foi criado ainda.\n");
        }
    }
    else if (strcmp(*args, "jobs") == 0)
    {
        if (bg_count == 0)
        {
            printf("Nenhum processo em background\n");
        }
        else
        {
            for (int i = 0; i < bg_count; i++)
            {
                printf("[%d] %d Running\n", i + 1, bg_processes[i]);
            }
        }
    }
    else if (strcmp(*args, "wait") == 0)
    {
        printf("Aguardando todos os processos em background...\n");
        while (bg_count > 0)
        {
            int status;
            pid_t terminated_pid = wait(NULL);
            for (int i = 0; i < bg_count; i++)
            {
                if (bg_processes[i] == terminated_pid)
                {
                    printf("[%d]+ Done\n", i + 1);
                    for (int j = i; j < bg_count - 1; j++)
                    {
                        bg_processes[j] = bg_processes[j + 1];
                    }
                    bg_count--;
                    break;
                }
            }
        }
    }
}

void clean_finished_processes()
{
    int status;
    pid_t pid;
    while ((pid = waitpid(-1, &status, WNOHANG)) > 0)
    {
        for (int i = 0; i < bg_count; i++)
        {
            if (bg_processes[i] == pid)
            {
                printf("[%d]+ Done\n", i + 1);
                for (int j = i; j < bg_count - 1; j++)
                {
                    bg_processes[j] = bg_processes[j + 1];
                }
                bg_count--;
                break;
            }
        }
    }
}

int main()
{
    char input[MAX_CMD_LEN];
    char *args[MAX_ARGS];
    int background;
    printf("Mini-Shell iniciado (PID: %d)\n", getpid());
    printf("Digite 'exit' para sair\n\n");
    while (1)
    {
        clean_finished_processes();
        printf("minishell> ");
        fflush(stdout);
        if (!fgets(input, sizeof(input), stdin))
        {
            break;
        }
        input[strcspn(input, "\n")] = 0;
        if (strlen(input) == 0)
        {
            continue;
        }
        parse_command(input, args, &background);
        if (args != NULL)
        {
            if (is_internal_command(args))
            {
                handle_internal_command(args);
            }
            else
            {
                execute_command(args, background);
            }
        }
    }
    printf("Shell encerrado!\n");
    return 0;
}