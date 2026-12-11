
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>

#define NAME_SIZE 50
#define READY 0
#define RUNNING 1
#define WAITING 2
#define TERMINATED 3

typedef struct PCB {
    int pid;
    char name[NAME_SIZE];
    int cpu_burst;
    int io_start_time;
    int io_duration;
    int remaining_cpu;
    int remaining_io;
    int cpu_executed;
    int state;
    int io_done;
    int killed;
    int completion_time;
} PCB;

typedef struct Node {
    PCB *process;
    struct Node *next;
    struct Node *prev;
} Node;

typedef struct Queue {
    Node *front;
    Node *rear;
    int size;
} Queue;

typedef struct HashEntry {
    int key;
    PCB *process;
    int status;
} HashEntry;

typedef struct HashMap {
    HashEntry *table;
    int capacity;
} HashMap;

typedef struct KillEvent {
    int pid;
    int kill_time;
} KillEvent;

int parse_integer(char *value, int *number) {
    char *end;
    long result = strtol(value, &end, 10);
    if (value == end || *end != '\0' ||
        result < 0 || result > INT_MAX) {
        return 0;
    }
    *number = (int)result;
    return 1;
}

void initialize_queue(Queue *queue) {
    queue->front = NULL;
    queue->rear = NULL;
    queue->size = 0;
}

int enqueue(Queue *queue, PCB *process) {
    Node *new_node = malloc(sizeof(Node));
    if (new_node == NULL) {
        return 0;
    }
    new_node->process = process;
    new_node->next = NULL;
    new_node->prev = queue->rear;
    if (queue->rear == NULL) {
        queue->front = new_node;
    }
    else {
        queue->rear->next = new_node;
    }
    queue->rear = new_node;
    queue->size++;
    return 1;
}

PCB *dequeue(Queue *queue) {
    if (queue->front == NULL) {
        return NULL;
    }
    Node *temp = queue->front;
    PCB *process = temp->process;
    queue->front = temp->next;
    if (queue->front == NULL) {
        queue->rear = NULL;
    }
    else {
        queue->front->prev = NULL;
    }
    free(temp);
    queue->size--;
    return process;
}

void remove_process(Queue *queue, PCB *process) {
    Node *current = queue->front;
    while (current != NULL) {
        if (current->process == process) {
            if (current->prev != NULL) {
                current->prev->next = current->next;
            }
            else {
                queue->front = current->next;
            }
            if (current->next != NULL) {
                current->next->prev = current->prev;
            }
            else {
                queue->rear = current->prev;
            }
            free(current);
            queue->size--;
            return;
        }
        current = current->next;
    }
}

int initialize_hashmap(HashMap *map, int count) {
    map->capacity = count * 2 + 1;
    map->table = calloc(map->capacity, sizeof(HashEntry));
    return map->table != NULL;
}

int insert_process(HashMap *map, PCB *process) {
    int index = process->pid % map->capacity;
    for (int i = 0; i < map->capacity; i++) {
        int current = (index + i) % map->capacity;
        if (map->table[current].status == 0) {
            map->table[current].key = process->pid;
            map->table[current].process = process;
            map->table[current].status = 1;
            return 1;
        }
        if (map->table[current].key == process->pid) {
            return 0;
        }
    }
    return 0;
}

PCB *search_process(HashMap *map, int pid) {
    int index = pid % map->capacity;
    for (int i = 0; i < map->capacity; i++) {
        int current = (index + i) % map->capacity;
        if (map->table[current].status == 0) {
            return NULL;
        }
        if (map->table[current].status == 1 &&
            map->table[current].key == pid) {
            return map->table[current].process;
        }
    }
    return NULL;
}

int add_process(PCB ***processes, int *count, int *capacity, char *name, int pid, int cpu, int io_start, int io_duration) {

    if (pid <= 0 || cpu <= 0 || (io_duration > 0 && io_start >= cpu)) {
        printf("Error: Invalid process details.\n");
        return 0;
    }
    for (int i = 0; i < *count; i++) {
        if ((*processes)[i]->pid == pid) {
            printf("Error: Duplicate PID %d.\n", pid);
            return 0;
        }
    }
    if (*count == *capacity) {
        int new_capacity = (*capacity == 0) ? 10 : *capacity * 2;
        PCB **temp = realloc(*processes, new_capacity * sizeof(PCB *));
        if (temp == NULL) {
            printf("Error: Memory allocation failed.\n");
            return 0;
        }
        *processes = temp;
        *capacity = new_capacity;
    }
    PCB *process = calloc(1, sizeof(PCB));
    if (process == NULL) {
        printf("Error: Memory allocation failed.\n");
        return 0;
    }
    process->pid = pid;
    strcpy(process->name, name);
    process->cpu_burst = cpu;
    process->io_start_time = io_start;
    process->io_duration = io_duration;
    process->remaining_cpu = cpu;
    process->remaining_io = io_duration;
    process->state = READY;
    (*processes)[(*count)++] = process;
    return 1;
}

int add_kill_event(KillEvent **events, int *count, int *capacity, int pid, int time) {
    if (pid <= 0 || time <= 0) {
        printf("Error: Invalid KILL event.\n");
        return 0;
    }
    if (*count == *capacity) {
        int new_capacity = (*capacity == 0) ? 10 : *capacity * 2;
        KillEvent *temp = realloc(*events, new_capacity * sizeof(KillEvent));
        if (temp == NULL) {
            printf("Error: Memory allocation failed.\n");
            return 0;
        }
        *events = temp;
        *capacity = new_capacity;
    }
    (*events)[*count].pid = pid;
    (*events)[*count].kill_time = time;
    (*count)++;
    return 1;
}

int compare_events(const void *a, const void *b) {
    const KillEvent *x = a;
    const KillEvent *y = b;
    return (x->kill_time > y->kill_time) - (x->kill_time < y->kill_time);
}

void terminate_process(Queue *terminated, PCB *process, int time, int killed) {
    process->state = TERMINATED;
    process->completion_time = time;
    process->killed = killed;
    if (!enqueue(terminated, process)) {
        printf("Error: Memory allocation failed.\n");
        exit(EXIT_FAILURE);
    }
}

void update_io(Queue *waiting, Queue *ready) {
    Node *current = waiting->front;
    while (current != NULL) {
        Node *next = current->next;
        PCB *process = current->process;
        process->remaining_io--;
        if (process->remaining_io == 0) {
            remove_process(waiting, process);
            process->state = READY;
            if (!enqueue(ready, process)) {
                printf("Error: Memory allocation failed.\n");
                exit(EXIT_FAILURE);
            }
        }
        current = next;
    }
}

int apply_kill_events(KillEvent *events, int event_count, int *event_index, int time,  HashMap *map, Queue *ready,  Queue *waiting, Queue *terminated, PCB **running, int *active_count) {
    int killed_running = 0;
    while (*event_index < event_count && events[*event_index].kill_time == time) {
        int pid = events[*event_index].pid;
        PCB *process = search_process(map, pid);
        (*event_index)++;
        if (process == NULL) {
            printf("Error: KILL PID %d not found.\n", pid);
            continue;
        }
        if (process->state == TERMINATED) {
            printf("Error: PID %d is already terminated.\n", pid);
            continue;
        }
        if (process->state == READY) {
            remove_process(ready, process);
        }
        else if (process->state == WAITING) {
            remove_process(waiting, process);
        }
        else if (process->state == RUNNING) {
            *running = NULL;
            killed_running = 1;
        }
        terminate_process(terminated, process, time, 1);
        (*active_count)--;
    }
    return killed_running;
}

void run_scheduler(HashMap *map, Queue *ready, Queue *waiting, Queue *terminated, KillEvent *events, int event_count, int process_count) {
    PCB *running = NULL;
    int time = 0;
    int event_index = 0;
    int active_count = process_count;
    while (active_count > 0) {
        time++;
        int killed_running = apply_kill_events(
            events, event_count, &event_index, time,
            map, ready, waiting, terminated,
            &running, &active_count
        );
        if (active_count == 0) {
            break;
        }
        if (running == NULL && ready->front != NULL &&
            !killed_running) {
            running = dequeue(ready);
            running->state = RUNNING;
        }
        if (running != NULL) {
            running->remaining_cpu--;
            running->cpu_executed++;
        }
        update_io(waiting, ready);
        if (running != NULL) {
            if (running->remaining_cpu == 0) {
                terminate_process(terminated, running, time, 0);
                running = NULL;
                active_count--;
            }
            else if (!running->io_done && running->cpu_executed == running->io_start_time && running->io_duration > 0) {
                running->io_done = 1;
                running->state = WAITING;
                if (!enqueue(waiting, running)) {
                    printf("Error: Memory allocation failed.\n");
                    exit(EXIT_FAILURE);
                }
                running = NULL;
            }
        }
    }
}

void display_results(PCB **processes, int count, Queue *terminated, int has_kill) {
    while (terminated->front != NULL) {
        dequeue(terminated);
    }
    printf("\n");
    if (has_kill) {
        printf("%-8s %-15s %-10s %-10s %-15s %-15s %-10s\n", "PID", "Name", "CPU", "IO", "Status", "Turnaround", "Waiting");
    }
    else {
        printf("%-8s %-15s %-10s %-10s %-15s %-10s\n", "PID", "Name", "CPU", "IO", "Turnaround", "Waiting");
    }
    for (int i = 0; i < count; i++) {
        PCB *process = processes[i];
        if (process->killed) {
            char status[30];
            sprintf(status, "KILLED at %d", process->completion_time);
            if (has_kill) {
                printf("%-8d %-15s %-10d %-10d %-15s %-15s %-10s\n", process->pid, process->name, process->cpu_burst, process->io_duration, status, "-", "-");
            }
        }
        else {
            int turnaround = process->completion_time;
            int waiting_time = turnaround - process->cpu_burst;
            if (has_kill) {
                printf("%-8d %-15s %-10d %-10d %-15s %-15d %-10d\n", process->pid, process->name, process->cpu_burst, process->io_duration, "OK", turnaround, waiting_time);
            }
            else {
                printf("%-8d %-15s %-10d %-10d %-15d %-10d\n", process->pid, process->name, process->cpu_burst, process->io_duration, turnaround, waiting_time);
            }
        }
    }
}

int main() {
    PCB **processes = NULL;
    int process_count = 0;
    int process_capacity = 0;
    KillEvent *events = NULL;
    int event_count = 0;
    int event_capacity = 0;
    Queue ready, waiting, terminated;
    HashMap map;
    initialize_queue(&ready);
    initialize_queue(&waiting);
    initialize_queue(&terminated);
    char line[256];

    printf("FCFS - Based OS Process Scheduling Simulator\n\n");
    printf("Enter process details:\n");
    printf("<name> <PID> <CPU_Burst> <IO_Start> <IO_Duration>\n\n");
    printf("For processes without I/O, enter: - -\n\n");
    printf("For KILL events, enter:\n");
    printf("KILL <PID> <Kill_Time>\n\n");
    printf("Enter END after entering all details.\n\n");

    while (fgets(line, sizeof(line), stdin) != NULL) {
        char first_word[NAME_SIZE];
        if (sscanf(line, "%49s", first_word) != 1) {
            continue;
        }
        if (strcmp(first_word, "END") == 0 ||
            strcmp(first_word, "end") == 0) {
            break;
        }
        if (strcmp(first_word, "KILL") == 0 ||
            strcmp(first_word, "kill") == 0) {
            char pid_text[32], time_text[32], extra[2];
            int pid, time;
            if (sscanf(line, "%31s %31s %31s %1s", first_word, pid_text, time_text, extra) != 3 || !parse_integer(pid_text, &pid) || !parse_integer(time_text, &time)) {
                printf("Error: Invalid KILL format.\n");
                continue;
            }
            add_kill_event(&events, &event_count, &event_capacity, pid, time);
        }
        else {
            char name[NAME_SIZE];
            char pid_text[32], cpu_text[32];
            char io_start_text[32], io_duration_text[32];
            char extra[2];
            int pid, cpu, io_start, io_duration;
            if (sscanf(line, "%49s %31s %31s %31s %31s %1s", name, pid_text, cpu_text, io_start_text, io_duration_text, extra) != 5) {
                printf("Error: Invalid process format.\n");
                continue;
            }
            if (!parse_integer(pid_text, &pid) || !parse_integer(cpu_text, &cpu)) {
                printf("Error: Invalid PID or CPU burst.\n");
                continue;
            }
            if (strcmp(io_start_text, "-") == 0 && strcmp(io_duration_text, "-") == 0) {
                io_start = 0;
                io_duration = 0;
            }
            else if (!parse_integer(io_start_text, &io_start) || !parse_integer(io_duration_text, &io_duration)) {
                printf("Error: Invalid I/O details. Use - - if no I/O.\n");
                continue;
            }
            add_process(&processes, &process_count, &process_capacity, name, pid, cpu, io_start, io_duration);
        }
    }
    if (process_count == 0) {
        printf("Error: No valid processes entered.\n");
        free(processes);
        free(events);
        return 0;
    }
    if (!initialize_hashmap(&map, process_count)) {
        printf("Error: HashMap allocation failed.\n");
        return EXIT_FAILURE;
    }
    for (int i = 0; i < process_count; i++) {
        PCB *process = processes[i];
        if (!insert_process(&map, process)) {
            printf("Error: HashMap insertion failed.\n");
            return EXIT_FAILURE;
        }
        if (process->io_start_time == 0 &&
            process->io_duration > 0) {
            process->io_done = 1;
            process->state = WAITING;
            if (!enqueue(&waiting, process)) {
                printf("Error: Memory allocation failed.\n");
                return EXIT_FAILURE;
            }
        }
        else {
            process->state = READY;
            if (!enqueue(&ready, process)) {
                printf("Error: Memory allocation failed.\n");
                return EXIT_FAILURE;
            }
        }
    }
    qsort(events, event_count, sizeof(KillEvent), compare_events);
    run_scheduler(&map, &ready, &waiting, &terminated, events, event_count, process_count);
    display_results(processes, process_count, &terminated, event_count > 0);
    for (int i = 0; i < process_count; i++) {
        free(processes[i]);
    }
    free(processes);
    free(events);
    free(map.table);
    return 0;
}
