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

int load_program(const char* filename, int* num_insts) {
    FILE* f = fopen(filename, "r");
    if (!f) { printf("Erro ao carregar %s\n", filename); return -1; }
    int start = mem_free_idx; char line[128]; int count = 0;
    while (fgets(line, sizeof(line), f)) {
        if (mem_free_idx >= MAX_MEM) break;
        char ins; char str_val[32] = "";
        if (sscanf(line, " %c %s", &ins, str_val) >= 1) {
            memory[mem_free_idx].ins = ins;
            if (ins == 'L') { strcpy(memory[mem_free_idx].nome, str_val); memory[mem_free_idx].n = 0; }
            else if (ins == 'M' || ins == 'A' || ins == 'S' || ins == 'C') { memory[mem_free_idx].n = atoi(str_val); }
            else { memory[mem_free_idx].n = 0; }
            mem_free_idx++; count++;
        }
    }
    fclose(f); *num_insts = count; return start;
}

void read_plan(const char* filename) {
    FILE* f = fopen(filename, "r");
    if (!f) return;
    char prog_name[32]; int start_t;
    while (fscanf(f, "%s %d", prog_name, &start_t) == 2) {
        int insts; int mem_start = load_program(prog_name, &insts);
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
        printf("PROCESSO EM EXECUCAO:\n  pid:%d ppid:%d prio:%d var:%d inicio:%d cpu:%d cmd:%s pc:%d\n", 
            p->pid, p->ppid, p->priority, p->var_value, p->start_time, p->cpu_time, p->name, p->pc - p->start);
    } else {
        printf("PROCESSO EM EXECUCAO: Nenhum\n");
    }
    printf("PROCESSOS PRONTOS A EXECUTAR:\n");
    for(int i=0; i<ready_count; i++) {
        PCB* p = &pcb_table[ready_queue[i]];
        printf("  pid:%d ppid:%d prio:%d var:%d inicio:%d cpu:%d cmd:%s\n", 
            p->pid, p->ppid, p->priority, p->var_value, p->start_time, p->cpu_time, p->name);
    }
    printf("PROCESSOS BLOQUEADOS:\n");
    for(int i=0; i<blocked_count; i++) {
        PCB* p = &pcb_table[blocked_queue[i]];
        printf("  pid:%d ppid:%d prio:%d var:%d inicio:%d cpu:%d cmd:%s\n", 
            p->pid, p->ppid, p->priority, p->var_value, p->start_time, p->cpu_time, p->name);
    }
    printf("PROCESSOS TERMINADOS:\n");
    for(int i=0; i<pcb_count; i++) {
        if(pcb_table[i].state == TERMINATED) {
            PCB* p = &pcb_table[i];
            printf("  pid:%d ppid:%d prio:%d var:%d inicio:%d fim:%d cpu:%d cmd:%s\n", 
                p->pid, p->ppid, p->priority, p->var_value, p->start_time, p->end_time, p->cpu_time, p->name);
        }
    }
    printf("------------------------\n\n");
}

void check_new_processes() {
    for (int i = 0; i < pcb_count; i++) {
        if (pcb_table[i].state == NEW && pcb_table[i].start_time <= global_time) {
            pcb_table[i].state = READY;
            ready_queue[ready_count++] = i;
        }
    }
}

void schedule() {
    if (running_process_idx == -1 && ready_count > 0) {
        running_process_idx = ready_queue[0];
        for(int i=1; i<ready_count; i++) ready_queue[i-1] = ready_queue[i];
        ready_count--;
        pcb_table[running_process_idx].state = RUNNING;
        current_quantum = 0;
    }
}

void do_fork(int parent_idx, int n) {
    PCB* parent = &pcb_table[parent_idx];
    PCB child = *parent; 
    child.pid = next_pid++;
    child.ppid = parent->pid;
    child.start_time = global_time;
    child.cpu_time = 0;
    parent->pc += n;
    child.state = READY;
    int child_idx = pcb_count++;
    pcb_table[child_idx] = child;
    ready_queue[ready_count++] = child_idx;
}

void do_exec(int idx, const char* prog) {
    int insts;
    int mem_start = load_program(prog, &insts);
    if (mem_start != -1) {
        PCB* p = &pcb_table[idx];
        p->start = mem_start;
        p->pc = mem_start;
        p->num_insts = insts;
        strcpy(p->name, prog);
    }
}

void process_control(const char* filename) {
    FILE* f = fopen(filename, "r");
    if (!f) return;
    char cmd[16];
    while (fscanf(f, "%s", cmd) == 1) {
        if (cmd[0] == 'E') {
            global_time += 1;
            check_new_processes();
            schedule();
            if (running_process_idx != -1) {
                PCB* p = &pcb_table[running_process_idx];
                if (p->pc >= p->start + p->num_insts) {
                    p->state = TERMINATED; p->end_time = global_time; running_process_idx = -1; continue;
                }
                instruction ins = memory[p->pc];
                p->pc++; p->cpu_time++; current_quantum++;
                switch (ins.ins) {
                    case 'M': p->var_value = ins.n; break;
                    case 'A': p->var_value += ins.n; break;
                    case 'S': p->var_value -= ins.n; break;
                    case 'B': p->state = BLOCKED; blocked_queue[blocked_count++] = running_process_idx; running_process_idx = -1; break;
                    case 'T': p->state = TERMINATED; p->end_time = global_time; running_process_idx = -1; break;
                    case 'C': do_fork(running_process_idx, ins.n); break;
                    case 'L': do_exec(running_process_idx, ins.nome); break;
                }
                if (running_process_idx != -1 && current_quantum >= time_quantum) {
                    p->state = READY; ready_queue[ready_count++] = running_process_idx; running_process_idx = -1;
                }
            }
        } else if (cmd[0] == 'I') {
            if (running_process_idx != -1) {
                pcb_table[running_process_idx].state = BLOCKED; blocked_queue[blocked_count++] = running_process_idx; running_process_idx = -1;
            }
        } else if (cmd[0] == 'D') {
            for(int i=0; i<blocked_count; i++) {
                int p_idx = blocked_queue[i]; pcb_table[p_idx].state = READY; ready_queue[ready_count++] = p_idx;
            }
            blocked_count = 0;
        } else if (cmd[0] == 'R') {
            print_report();
        } else if (cmd[0] == 'T') {
            print_report(); break;
        }
    }
    fclose(f);
}

int main() {
    read_plan("plan.txt");
    process_control("control.txt");
    return 0;
}
