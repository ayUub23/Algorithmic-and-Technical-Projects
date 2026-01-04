/******************************************************************************
 * SJF (Shortest Job First) CPU Scheduling Algorithm Implementation
 * 
 * Features:
 * - Non-preemptive SJF algorithm
 * - Interactive process input
 * - File input support
 * - Gantt chart visualization
 * - Performance metrics calculation
 * - Process comparison and analysis
 * - Works on Linux and Windows
 * 
 * Compilation:
 *   gcc sjf_scheduler.c -o sjf_scheduler -lm
 * 
 * Usage:
 *   ./sjf_scheduler
 * 
 * Input format for files:
 *   Process_ID Arrival_Time Burst_Time
 *   1 0 5
 *   2 1 3
 *   3 2 8
 * 
 *****************************************************************************/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <math.h>
#include <limits.h>

#ifdef _WIN32
    #include <windows.h>
    #define CLEAR_SCREEN() system("cls")
    #define COLOR_RESET ""
    #define COLOR_RED ""
    #define COLOR_GREEN ""
    #define COLOR_YELLOW ""
    #define COLOR_BLUE ""
    #define COLOR_MAGENTA ""
    #define COLOR_CYAN ""
    #define COLOR_WHITE ""
#else
    #define CLEAR_SCREEN() system("clear")
    #define COLOR_RESET "\033[0m"
    #define COLOR_RED "\033[31m"
    #define COLOR_GREEN "\033[32m"
    #define COLOR_YELLOW "\033[33m"
    #define COLOR_BLUE "\033[34m"
    #define COLOR_MAGENTA "\033[35m"
    #define COLOR_CYAN "\033[36m"
    #define COLOR_WHITE "\033[37m"
#endif

#define MAX_PROCESSES 100
#define MAX_NAME_LEN 20
#define MAX_FILENAME 100

// Process structure
typedef struct {
    int pid;              // Process ID
    char name[MAX_NAME_LEN]; // Process name
    int arrival_time;     // Arrival time
    int burst_time;       // CPU burst time
    int start_time;       // Start time of execution
    int completion_time;  // Completion time
    int waiting_time;     // Waiting time
    int turnaround_time;  // Turnaround time
    int response_time;    // Response time
    bool completed;       // Completion status
} Process;

// Gantt chart entry structure
typedef struct {
    int pid;
    char name[MAX_NAME_LEN];
    int start_time;
    int end_time;
} GanttEntry;

// Global variables
Process processes[MAX_PROCESSES];
int process_count = 0;
GanttEntry gantt_chart[MAX_PROCESSES * 2]; // Allow for idle time
int gantt_count = 0;
double avg_waiting_time = 0.0;
double avg_turnaround_time = 0.0;
double throughput = 0.0;
int total_execution_time = 0;

/******************************************************************************
 * Utility Functions
 *****************************************************************************/

// Clear input buffer
void clear_input_buffer() {
    int c;
    while ((c = getchar()) != '\n' && c != EOF);
}

// Get integer input with validation
int get_integer_input(const char* prompt, int min, int max) {
    int value;
    while (1) {
        printf("%s", prompt);
        if (scanf("%d", &value) == 1) {
            if (value >= min && value <= max) {
                clear_input_buffer();
                return value;
            }
        } else {
            clear_input_buffer();
        }
        printf("%sInvalid input! Please enter a number between %d and %d.%s\n", 
               COLOR_RED, min, max, COLOR_RESET);
    }
}

// Wait for Enter key
void wait_for_enter() {
    printf("\n%sPress Enter to continue...%s", COLOR_YELLOW, COLOR_RESET);
    clear_input_buffer();
    getchar();
}

// Print separator line
void print_separator(int length) {
    for (int i = 0; i < length; i++) {
        printf("═");
    }
    printf("\n");
}

// Print header
void print_header(const char* title) {
    printf("\n%s", COLOR_CYAN);
    print_separator(60);
    printf("  %s\n", title);
    print_separator(60);
    printf("%s", COLOR_RESET);
}

// Print process table header
void print_process_header() {
    printf("\n%-5s %-8s %-8s %-8s %-8s %-10s %-10s %-12s %-10s\n",
           "PID", "Name", "Arrival", "Burst", "Start", "Complete", "Waiting", 
           "Turnaround", "Response");
    printf("%s", COLOR_WHITE);
    for (int i = 0; i < 85; i++) printf("-");
    printf("%s\n", COLOR_RESET);
}

// Print a single process
void print_process(Process p) {
    printf("%-5d %-8s %-8d %-8d %-8d %-10d %-10d %-12d %-10d\n",
           p.pid, p.name, p.arrival_time, p.burst_time, p.start_time,
           p.completion_time, p.waiting_time, p.turnaround_time, p.response_time);
}

/******************************************************************************
 * Process Management Functions
 *****************************************************************************/

// Create a new process
Process create_process(int pid, const char* name, int arrival, int burst) {
    Process p;
    p.pid = pid;
    strncpy(p.name, name, MAX_NAME_LEN - 1);
    p.name[MAX_NAME_LEN - 1] = '\0';
    p.arrival_time = arrival;
    p.burst_time = burst;
    p.start_time = -1;
    p.completion_time = -1;
    p.waiting_time = 0;
    p.turnaround_time = 0;
    p.response_time = -1;
    p.completed = false;
    return p;
}

// Add a process to the array
void add_process(Process p) {
    if (process_count < MAX_PROCESSES) {
        processes[process_count] = p;
        process_count++;
        printf("%sProcess %s (PID: %d) added successfully!%s\n", 
               COLOR_GREEN, p.name, p.pid, COLOR_RESET);
    } else {
        printf("%sError: Maximum number of processes reached!%s\n", 
               COLOR_RED, COLOR_RESET);
    }
}

// Reset all processes for new calculation
void reset_processes() {
    for (int i = 0; i < process_count; i++) {
        processes[i].start_time = -1;
        processes[i].completion_time = -1;
        processes[i].waiting_time = 0;
        processes[i].turnaround_time = 0;
        processes[i].response_time = -1;
        processes[i].completed = false;
    }
    gantt_count = 0;
    avg_waiting_time = 0.0;
    avg_turnaround_time = 0.0;
    throughput = 0.0;
    total_execution_time = 0;
}

// Find the shortest job that has arrived by a given time
int find_shortest_job(int current_time) {
    int shortest_index = -1;
    int shortest_burst = INT_MAX;
    
    for (int i = 0; i < process_count; i++) {
        if (!processes[i].completed && 
            processes[i].arrival_time <= current_time && 
            processes[i].burst_time < shortest_burst) {
            shortest_burst = processes[i].burst_time;
            shortest_index = i;
        }
    }
    
    return shortest_index;
}

// Sort processes by arrival time (for initial ordering)
void sort_by_arrival() {
    for (int i = 0; i < process_count - 1; i++) {
        for (int j = 0; j < process_count - i - 1; j++) {
            if (processes[j].arrival_time > processes[j + 1].arrival_time) {
                Process temp = processes[j];
                processes[j] = processes[j + 1];
                processes[j + 1] = temp;
            }
        }
    }
}

// Sort processes by burst time (for SJF)
void sort_by_burst() {
    for (int i = 0; i < process_count - 1; i++) {
        for (int j = 0; j < process_count - i - 1; j++) {
            if (processes[j].burst_time > processes[j + 1].burst_time) {
                Process temp = processes[j];
                processes[j] = processes[j + 1];
                processes[j + 1] = temp;
            }
        }
    }
}

/******************************************************************************
 * SJF Algorithm Implementation
 *****************************************************************************/

// Non-preemptive SJF scheduling algorithm
void sjf_scheduling() {
    reset_processes();
    
    // Create a copy of processes for manipulation
    Process temp_processes[MAX_PROCESSES];
    for (int i = 0; i < process_count; i++) {
        temp_processes[i] = processes[i];
    }
    
    int current_time = 0;
    int completed = 0;
    
    printf("%s\nRunning SJF Scheduling Algorithm...%s\n", COLOR_YELLOW, COLOR_RESET);
    
    while (completed < process_count) {
        int shortest_index = find_shortest_job(current_time);
        
        if (shortest_index == -1) {
            // No process has arrived yet, advance time
            current_time++;
            continue;
        }
        
        Process* p = &temp_processes[shortest_index];
        
        // Set start time if this is first execution
        if (p->start_time == -1) {
            p->start_time = current_time;
            p->response_time = p->start_time - p->arrival_time;
        }
        
        // Add to Gantt chart
        if (gantt_count < MAX_PROCESSES * 2 - 1) {
            gantt_chart[gantt_count].pid = p->pid;
            strcpy(gantt_chart[gantt_count].name, p->name);
            gantt_chart[gantt_count].start_time = current_time;
            gantt_chart[gantt_count].end_time = current_time + p->burst_time;
            gantt_count++;
        }
        
        // Execute the process (non-preemptive)
        current_time += p->burst_time;
        
        // Calculate completion metrics
        p->completion_time = current_time;
        p->turnaround_time = p->completion_time - p->arrival_time;
        p->waiting_time = p->turnaround_time - p->burst_time;
        p->completed = true;
        completed++;
        
        printf("  Executed %s (PID: %d) from time %d to %d\n",
               p->name, p->pid, p->start_time, p->completion_time);
    }
    
    // Copy results back to main array
    for (int i = 0; i < process_count; i++) {
        for (int j = 0; j < process_count; j++) {
            if (processes[i].pid == temp_processes[j].pid) {
                processes[i] = temp_processes[j];
                break;
            }
        }
    }
    
    total_execution_time = current_time;
}

/******************************************************************************
 * Performance Calculation Functions
 *****************************************************************************/

// Calculate performance metrics
void calculate_metrics() {
    double total_waiting = 0.0;
    double total_turnaround = 0.0;
    
    for (int i = 0; i < process_count; i++) {
        total_waiting += processes[i].waiting_time;
        total_turnaround += processes[i].turnaround_time;
    }
    
    avg_waiting_time = total_waiting / process_count;
    avg_turnaround_time = total_turnaround / process_count;
    throughput = (double)process_count / total_execution_time;
}

// Display performance metrics
void display_metrics() {
    print_header("PERFORMANCE METRICS");
    
    printf("\n%sSummary Statistics:%s\n", COLOR_GREEN, COLOR_RESET);
    printf("╔════════════════════════════════════════════════════════════╗\n");
    printf("║ %-58s ║\n", "Metric");
    printf("╠════════════════════════════════════════════════════════════╣\n");
    printf("║ Average Waiting Time: %-36.2f ║\n", avg_waiting_time);
    printf("║ Average Turnaround Time: %-33.2f ║\n", avg_turnaround_time);
    printf("║ Throughput: %-45.3f ║\n", throughput);
    printf("║ Total Execution Time: %-39d ║\n", total_execution_time);
    printf("║ Number of Processes: %-39d ║\n", process_count);
    printf("╚════════════════════════════════════════════════════════════╝\n");
    
    // Find process with best and worst metrics
    int best_waiting_idx = 0;
    int worst_waiting_idx = 0;
    int best_turnaround_idx = 0;
    int worst_turnaround_idx = 0;
    
    for (int i = 1; i < process_count; i++) {
        if (processes[i].waiting_time < processes[best_waiting_idx].waiting_time) {
            best_waiting_idx = i;
        }
        if (processes[i].waiting_time > processes[worst_waiting_idx].waiting_time) {
            worst_waiting_idx = i;
        }
        if (processes[i].turnaround_time < processes[best_turnaround_idx].turnaround_time) {
            best_turnaround_idx = i;
        }
        if (processes[i].turnaround_time > processes[worst_turnaround_idx].turnaround_time) {
            worst_turnaround_idx = i;
        }
    }
    
    printf("\n%sBest and Worst Performing Processes:%s\n", COLOR_YELLOW, COLOR_RESET);
    printf("┌────────────────────────────────────────────────────────────┐\n");
    printf("│ %-60s │\n", "Best Waiting Time:");
    printf("│   Process: %s (PID: %d) - Waiting Time: %d               │\n",
           processes[best_waiting_idx].name, processes[best_waiting_idx].pid,
           processes[best_waiting_idx].waiting_time);
    printf("├────────────────────────────────────────────────────────────┤\n");
    printf("│ %-60s │\n", "Worst Waiting Time:");
    printf("│   Process: %s (PID: %d) - Waiting Time: %d              │\n",
           processes[worst_waiting_idx].name, processes[worst_waiting_idx].pid,
           processes[worst_waiting_idx].waiting_time);
    printf("└────────────────────────────────────────────────────────────┘\n");
}

/******************************************************************************
 * Visualization Functions
 *****************************************************************************/

// Display Gantt chart
void display_gantt_chart() {
    print_header("GANTT CHART");
    
    if (gantt_count == 0) {
        printf("%sNo processes scheduled yet!%s\n", COLOR_RED, COLOR_RESET);
        return;
    }
    
    // Draw top border
    printf("┌");
    for (int i = 0; i < gantt_count; i++) {
        int width = gantt_chart[i].end_time - gantt_chart[i].start_time;
        for (int j = 0; j < width * 2 + 2; j++) {
            printf("─");
        }
        if (i < gantt_count - 1) printf("┬");
        else printf("┐\n");
    }
    
    // Draw process names
    printf("│");
    for (int i = 0; i < gantt_count; i++) {
        int width = gantt_chart[i].end_time - gantt_chart[i].start_time;
        int spaces = (width * 2 + 2 - strlen(gantt_chart[i].name) - 2) / 2;
        
        printf(" ");
        for (int j = 0; j < spaces; j++) printf(" ");
        printf("%s", gantt_chart[i].name);
        for (int j = 0; j < (width * 2 + 2 - strlen(gantt_chart[i].name) - 2 - spaces); j++) printf(" ");
        printf(" │");
    }
    printf("\n");
    
    // Draw middle border
    printf("├");
    for (int i = 0; i < gantt_count; i++) {
        int width = gantt_chart[i].end_time - gantt_chart[i].start_time;
        for (int j = 0; j < width * 2 + 2; j++) {
            printf("─");
        }
        if (i < gantt_count - 1) printf("┼");
        else printf("┤\n");
    }
    
    // Draw time markers
    printf("0");
    for (int i = 0; i < gantt_count; i++) {
        int width = gantt_chart[i].end_time - gantt_chart[i].start_time;
        for (int j = 0; j < width * 2 + 2; j++) {
            printf(" ");
        }
        printf("%d", gantt_chart[i].end_time);
    }
    printf("\n");
    
    // Draw bottom border
    printf("└");
    for (int i = 0; i < gantt_count; i++) {
        int width = gantt_chart[i].end_time - gantt_chart[i].start_time;
        for (int j = 0; j < width * 2 + 2; j++) {
            printf("─");
        }
        if (i < gantt_count - 1) printf("┴");
        else printf("┘\n");
    }
}

// Display process timeline
void display_timeline() {
    print_header("PROCESS TIMELINE");
    
    if (process_count == 0) {
        printf("%sNo processes to display!%s\n", COLOR_RED, COLOR_RESET);
        return;
    }
    
    for (int i = 0; i < process_count; i++) {
        Process p = processes[i];
        printf("\n%s (PID: %d):\n", p.name, p.pid);
        printf("  Arrival: %d | Start: %d | Burst: %d | Complete: %d\n",
               p.arrival_time, p.start_time, p.burst_time, p.completion_time);
        
        // Draw timeline bar
        printf("  [");
        // Before arrival
        for (int j = 0; j < p.arrival_time; j++) printf(".");
        
        // Before start (waiting)
        for (int j = p.arrival_time; j < p.start_time; j++) printf("_");
        
        // During execution
        for (int j = p.start_time; j < p.completion_time; j++) printf("#");
        
        printf("]\n");
        
        // Labels
        printf("  ");
        for (int j = 0; j < p.arrival_time; j++) printf(" ");
        printf("A");
        for (int j = p.arrival_time + 1; j < p.start_time; j++) printf(" ");
        printf("S");
        for (int j = p.start_time + 1; j < p.completion_time; j++) printf(" ");
        printf("C\n");
    }
}

/******************************************************************************
 * File Operations
 *****************************************************************************/

// Load processes from file
void load_from_file(const char* filename) {
    FILE* file = fopen(filename, "r");
    if (!file) {
        printf("%sError: Cannot open file '%s'!%s\n", COLOR_RED, filename, COLOR_RESET);
        return;
    }
    
    printf("%sLoading processes from '%s'...%s\n", COLOR_YELLOW, filename, COLOR_RESET);
    
    // Reset current processes
    process_count = 0;
    
    int pid, arrival, burst;
    char name[MAX_NAME_LEN];
    int loaded_count = 0;
    
    while (fscanf(file, "%d %s %d %d", &pid, name, &arrival, &burst) == 4) {
        if (process_count < MAX_PROCESSES) {
            Process p = create_process(pid, name, arrival, burst);
            add_process(p);
            loaded_count++;
        } else {
            printf("%sWarning: Maximum processes reached, some may be skipped.%s\n",
                   COLOR_YELLOW, COLOR_RESET);
            break;
        }
    }
    
    fclose(file);
    printf("%sSuccessfully loaded %d processes from file.%s\n", 
           COLOR_GREEN, loaded_count, COLOR_RESET);
}

// Save results to file
void save_results(const char* filename) {
    FILE* file = fopen(filename, "w");
    if (!file) {
        printf("%sError: Cannot create file '%s'!%s\n", COLOR_RED, filename, COLOR_RESET);
        return;
    }
    
    fprintf(file, "SJF CPU Scheduling Results\n");
    fprintf(file, "===========================\n\n");
    
    fprintf(file, "Process Details:\n");
    fprintf(file, "PID\tName\tArrival\tBurst\tStart\tComplete\tWaiting\tTurnaround\tResponse\n");
    
    for (int i = 0; i < process_count; i++) {
        Process p = processes[i];
        fprintf(file, "%d\t%s\t%d\t%d\t%d\t%d\t\t%d\t%d\t\t%d\n",
                p.pid, p.name, p.arrival_time, p.burst_time, p.start_time,
                p.completion_time, p.waiting_time, p.turnaround_time, p.response_time);
    }
    
    fprintf(file, "\nPerformance Metrics:\n");
    fprintf(file, "Average Waiting Time: %.2f\n", avg_waiting_time);
    fprintf(file, "Average Turnaround Time: %.2f\n", avg_turnaround_time);
    fprintf(file, "Throughput: %.3f processes/unit time\n", throughput);
    fprintf(file, "Total Execution Time: %d\n", total_execution_time);
    
    fprintf(file, "\nGantt Chart:\n");
    for (int i = 0; i < gantt_count; i++) {
        fprintf(file, "[%s: %d-%d] ", gantt_chart[i].name,
                gantt_chart[i].start_time, gantt_chart[i].end_time);
    }
    fprintf(file, "\n");
    
    fclose(file);
    printf("%sResults saved to '%s'%s\n", COLOR_GREEN, filename, COLOR_RESET);
}

/******************************************************************************
 * User Interface Functions
 *****************************************************************************/

// Display main menu
void display_menu() {
    CLEAR_SCREEN();
    printf("%s", COLOR_BLUE);
    print_separator(60);
    printf("          SJF CPU SCHEDULING SIMULATOR\n");
    print_separator(60);
    printf("%s", COLOR_RESET);
    
    printf("\n%sMain Menu:%s\n", COLOR_CYAN, COLOR_RESET);
    printf("1. Add Process Manually\n");
    printf("2. Load Processes from File\n");
    printf("3. View Current Processes\n");
    printf("4. Run SJF Scheduling\n");
    printf("5. View Gantt Chart\n");
    printf("6. View Performance Metrics\n");
    printf("7. View Process Timeline\n");
    printf("8. Save Results to File\n");
    printf("9. Reset All Data\n");
    printf("0. Exit\n");
    
    printf("\nCurrent Status: %d processes loaded\n", process_count);
    print_separator(60);
}

// Add processes manually
void add_process_manual() {
    print_header("ADD PROCESS MANUALLY");
    
    int count = get_integer_input("Number of processes to add (1-20): ", 1, 20);
    
    for (int i = 0; i < count; i++) {
        printf("\n--- Process %d ---\n", i + 1);
        
        int pid = get_integer_input("Process ID: ", 1, 1000);
        
        char name[MAX_NAME_LEN];
        printf("Process Name: ");
        scanf("%s", name);
        clear_input_buffer();
        
        int arrival = get_integer_input("Arrival Time: ", 0, 1000);
        int burst = get_integer_input("Burst Time: ", 1, 1000);
        
        Process p = create_process(pid, name, arrival, burst);
        add_process(p);
    }
    
    printf("\n%sAll processes added successfully!%s\n", COLOR_GREEN, COLOR_RESET);
    wait_for_enter();
}

// View current processes
void view_processes() {
    print_header("CURRENT PROCESSES");
    
    if (process_count == 0) {
        printf("%sNo processes loaded!%s\n", COLOR_RED, COLOR_RESET);
    } else {
        print_process_header();
        for (int i = 0; i < process_count; i++) {
            print_process(processes[i]);
        }
        printf("\nTotal: %d processes\n", process_count);
    }
    
    wait_for_enter();
}

// Run SJF scheduling
void run_sjf() {
    if (process_count == 0) {
        printf("%sNo processes to schedule!%s\n", COLOR_RED, COLOR_RESET);
        wait_for_enter();
        return;
    }
    
    print_header("RUNNING SJF SCHEDULING");
    
    // Sort by arrival time initially
    sort_by_arrival();
    
    // Run SJF algorithm
    sjf_scheduling();
    
    // Calculate metrics
    calculate_metrics();
    
    printf("\n%sSJF Scheduling Completed Successfully!%s\n", COLOR_GREEN, COLOR_RESET);
    printf("Total Execution Time: %d\n", total_execution_time);
    
    // Display results
    printf("\n%sProcess Execution Order:%s\n", COLOR_YELLOW, COLOR_RESET);
    for (int i = 0; i < gantt_count; i++) {
        printf("%s ", gantt_chart[i].name);
    }
    printf("\n");
    
    wait_for_enter();
}

// Reset all data
void reset_all() {
    process_count = 0;
    gantt_count = 0;
    avg_waiting_time = 0.0;
    avg_turnaround_time = 0.0;
    throughput = 0.0;
    total_execution_time = 0;
    
    printf("%sAll data has been reset!%s\n", COLOR_GREEN, COLOR_RESET);
    wait_for_enter();
}

/******************************************************************************
 * Main Function
 *****************************************************************************/

int main() {
    int choice;
    
    printf("%sSJF CPU Scheduling Algorithm - Single File Implementation%s\n\n",
           COLOR_MAGENTA, COLOR_RESET);
    
    do {
        display_menu();
        choice = get_integer_input("\nEnter your choice (0-9): ", 0, 9);
        
        switch (choice) {
            case 1:
                add_process_manual();
                break;
                
            case 2: {
                char filename[MAX_FILENAME];
                printf("Enter filename: ");
                scanf("%s", filename);
                clear_input_buffer();
                load_from_file(filename);
                wait_for_enter();
                break;
            }
                
            case 3:
                view_processes();
                break;
                
            case 4:
                run_sjf();
                break;
                
            case 5:
                display_gantt_chart();
                wait_for_enter();
                break;
                
            case 6:
                if (process_count > 0 && total_execution_time > 0) {
                    display_metrics();
                } else {
                    printf("%sPlease run SJF scheduling first!%s\n", COLOR_RED, COLOR_RESET);
                }
                wait_for_enter();
                break;
                
            case 7:
                if (process_count > 0 && total_execution_time > 0) {
                    display_timeline();
                } else {
                    printf("%sPlease run SJF scheduling first!%s\n", COLOR_RED, COLOR_RESET);
                }
                wait_for_enter();
                break;
                
            case 8: {
                if (process_count == 0) {
                    printf("%sNo results to save!%s\n", COLOR_RED, COLOR_RESET);
                    wait_for_enter();
                    break;
                }
                char filename[MAX_FILENAME];
                printf("Enter filename to save results: ");
                scanf("%s", filename);
                clear_input_buffer();
                save_results(filename);
                wait_for_enter();
                break;
            }
                
            case 9:
                reset_all();
                break;
                
            case 0:
                printf("\n%sThank you for using SJF Scheduling Simulator!%s\n",
                       COLOR_GREEN, COLOR_RESET);
                printf("Goodbye!\n");
                break;
                
            default:
                printf("%sInvalid choice! Please try again.%s\n", COLOR_RED, COLOR_RESET);
                wait_for_enter();
        }
        
    } while (choice != 0);
    
    return 0;
}