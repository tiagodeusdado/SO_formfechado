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

int load_program(const char* filename, int* num_insts) { /*... codigo da fase 2 ...*/ 
    FILE* f = fopen(filename, "r");
    if (!f) return -1;
    int start = mem_free_idx;
    char line[128];
    int count = 0;
    while (fgets(line, sizeof(line), f)) {
        if (mem_free_idx >= MAX_MEM) break;
        char ins;
        char str_val[32] = "";
        if (sscanf(line, " %c %s", &ins, str_val) >= 1) {
            memory[mem_free_idx].ins = ins;
            if (ins == 'L') { strcpy(memory[mem_free_idx].nome, str_val); memory[mem_free_idx].n = 0; }
            else if (ins == 'M' || ins == 'A' || ins == 'S' || ins == 'C') { memory[mem_free_idx].n = atoi(str_val); }
            else { memory[mem_free_idx].n = 0; }
            mem_free_idx++; count++;
        }
    }
    fclose(f);
    *num_insts = count;
    return start;
}

void read_plan(const char* filename) { /*... codigo da fase 2 ...*/ 
    FILE* f = fopen(filename, "r");
    if (!f) return;
    char prog_name[32];
    int start_t;
    while (fscanf(f, "%s %d", prog_name, &start_t) == 2) {
        int insts;
        int mem_start = load_program(prog_name, &insts);
        if (mem_start != -1) {
            PCB p; strcpy(p.name, prog_name); p.start = mem_start; p.num_insts = insts; p.pid = next_pid++; p.ppid = 0;
            p.priority = 1; p.pc = mem_start; p.state = NEW; p.var_value = 0; p.start_time = start_t; p.end_time = 0; p.cpu_time = 0;
            pcb_table[pcb_count++] = p;
        }
    }
    fclose(f);
}

void print_report() {
    printf("--- TEMPO ACTUAL: %d ---\n", global_time);
    if (running_process_idx != -1) {
        PCB* p = &pcb_table[running_process_idx];
        printf("PROCESSO EM EXECUCAO:\n  pid:%d ppid:%d prio:%d var:%d inicio:%d cpu:%d cmd:%s\n", 
            p->pid, p->ppid, p->priority, p->var_value, p->start_time, p->cpu_time, p->name);
    } else {
        printf("PROCESSO EM EXECUCAO: Nenhum\n");
    }
    printf("PROCESSOS PRONTOS A EXECUTAR: %d\n", ready_count);
    printf("PROCESSOS BLOQUEADOS: %d\n", blocked_count);
    printf("------------------------\n\n");
}

void process_control(const char* filename) {
    FILE* f = fopen(filename, "r");
    if (!f) return;
    char cmd[16];
    while (fscanf(f, "%s", cmd) == 1) {
        if (cmd[0] == 'E') {
            global_time += 1;
            // Simulacao Basica de Execucao (sem escalonamento completo)
            if (running_process_idx == -1 && pcb_count > 0) running_process_idx = 0; // forca primeiro processo
            
            if (running_process_idx != -1) {
                PCB* p = &pcb_table[running_process_idx];
                instruction ins = memory[p->pc];
                p->pc++; p->cpu_time++;
                switch (ins.ins) {
                    case 'M': p->var_value = ins.n; break;
                    case 'A': p->var_value += ins.n; break;
                    case 'S': p->var_value -= ins.n; break;
                    case 'T': p->state = TERMINATED; p->end_time = global_time; running_process_idx = -1; break;
                }
            }
        }
        else if (cmd[0] == 'I') { printf("Processar I\n"); }
        else if (cmd[0] == 'D') { printf("Processar D\n"); }
        else if (cmd[0] == 'R') { print_report(); }
        else if (cmd[0] == 'T') { print_report(); break; }
    }
    fclose(f);
}

int main() {
    read_plan("plan.txt");
    process_control("control.txt");
    return 0;
}
