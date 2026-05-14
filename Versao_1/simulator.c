#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_MEM 1000
#define MAX_PROCESSES 50

typedef struct {
    char ins;
    int n;
    char nome[32];
} instruction;

typedef enum { NEW, READY, RUNNING, BLOCKED, TERMINATED } ProcessState;

typedef struct {
    char name[32];
    int start;       
    int num_insts;   
    int pid;
    int ppid;
    int priority;
    int pc;          
    ProcessState state;
    int var_value;   
    int start_time;
    int end_time;
    int cpu_time;
} PCB;

instruction memory[MAX_MEM];
int mem_free_idx = 0;

PCB pcb_table[MAX_PROCESSES];
int pcb_count = 0;
int next_pid = 1;

int global_time = 0;
int running_process_idx = -1;

int ready_queue[MAX_PROCESSES];
int ready_count = 0;

int blocked_queue[MAX_PROCESSES];
int blocked_count = 0;

int time_quantum = 3;
int current_quantum = 0;

int main() {
    printf("Simulador Iniciado - Fase 1: Estruturas de Dados Criadas\n");
    return 0;
}
