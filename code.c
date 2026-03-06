/*
 * ================================================
 *   CUSTOM MEMORY ALLOCATOR IN C
 *   Simulates malloc / free using a Free List
 *   Strategies: First Fit, Best Fit, Worst Fit
 * ================================================
 */

#include <stdio.h>
#include <string.h>

#define MEMORY_SIZE  1024   // Total simulated memory in bytes
#define MAX_BLOCKS   50     // Max number of blocks

// ─────────────────────────────────────────
// BLOCK STRUCTURE
// Each block represents a chunk of memory
// ─────────────────────────────────────────
typedef struct {
    int  start;       // Start position in memory
    int  size;        // Size of this block in bytes
    int  is_free;     // 1 = FREE, 0 = USED
    char label[20];   // Name tag (e.g. "A", "B") for used blocks
} Block;

// ─────────────────────────────────────────
// GLOBAL MEMORY STATE
// ─────────────────────────────────────────
Block memory[MAX_BLOCKS];
int   num_blocks = 0;

// ─────────────────────────────────────────
// INIT: Start with one big free block
// ─────────────────────────────────────────
void init_memory() {
    memory[0].start   = 0;
    memory[0].size    = MEMORY_SIZE;
    memory[0].is_free = 1;
    strcpy(memory[0].label, "FREE");
    num_blocks = 1;
    printf("[INIT] Memory initialized: %d bytes available.\n\n", MEMORY_SIZE);
}

// ─────────────────────────────────────────
// DISPLAY: Visual memory map
// ─────────────────────────────────────────
void display_memory() {
    printf("\n========== MEMORY MAP (%d bytes total) ==========\n", MEMORY_SIZE);
    printf("%-6s %-8s %-8s %-10s %s\n", "Block", "Start", "Size", "Status", "Label");
    printf("--------------------------------------------------\n");

    int total_free = 0, total_used = 0;
    for (int i = 0; i < num_blocks; i++) {
        printf("  [%2d]  %-8d %-8d %-10s %s\n",
               i,
               memory[i].start,
               memory[i].size,
               memory[i].is_free ? "FREE" : "USED",
               memory[i].label);

        if (memory[i].is_free) total_free += memory[i].size;
        else                   total_used += memory[i].size;
    }

    printf("--------------------------------------------------\n");

    // Visual bar
    printf("\nVisual: [");
    for (int i = 0; i < num_blocks; i++) {
        int bar_len = (memory[i].size * 40) / MEMORY_SIZE;
        if (bar_len < 1) bar_len = 1;
        char ch = memory[i].is_free ? '.' : memory[i].label[0];
        for (int j = 0; j < bar_len; j++) printf("%c", ch);
    }
    printf("]\n");
    printf("         (. = FREE  |  Letter = USED block)\n");
    printf("\nTotal Used: %d bytes | Total Free: %d bytes\n\n",
           total_used, total_free);
}

// ─────────────────────────────────────────
// HELPER: Insert a new block at position idx
// Shifts all blocks after idx to the right
// ─────────────────────────────────────────
void insert_block(int idx, int start, int size, int is_free, const char *label) {
    for (int i = num_blocks; i > idx; i--)
        memory[i] = memory[i - 1];

    memory[idx].start   = start;
    memory[idx].size    = size;
    memory[idx].is_free = is_free;
    strcpy(memory[idx].label, label);
    num_blocks++;
}

// ─────────────────────────────────────────
// HELPER: Merge adjacent free blocks
// Prevents external fragmentation
// ─────────────────────────────────────────
void merge_free_blocks() {
    for (int i = 0; i < num_blocks - 1; i++) {
        if (memory[i].is_free && memory[i + 1].is_free) {
            // Merge i and i+1
            memory[i].size += memory[i + 1].size;
            // Shift remaining blocks left
            for (int j = i + 1; j < num_blocks - 1; j++)
                memory[j] = memory[j + 1];
            num_blocks--;
            i--; // Re-check same position
        }
    }
}

// ─────────────────────────────────────────
// ALLOCATE — First Fit
// Finds the FIRST free block big enough
// ─────────────────────────────────────────
void allocate_first_fit(int size, const char *label) {
    for (int i = 0; i < num_blocks; i++) {
        if (memory[i].is_free && memory[i].size >= size) {
            int leftover = memory[i].size - size;

            // Mark this block as used
            memory[i].is_free = 0;
            memory[i].size    = size;
            strcpy(memory[i].label, label);

            // If leftover space, create a new free block after
            if (leftover > 0)
                insert_block(i + 1, memory[i].start + size, leftover, 1, "FREE");

            printf("[ALLOC-FF] '%s' allocated %d bytes at start=%d\n",
                   label, size, memory[i].start);
            return;
        }
    }
    printf("[ALLOC-FF] FAILED — Not enough contiguous memory for %d bytes!\n", size);
}

// ─────────────────────────────────────────
// ALLOCATE — Best Fit
// Finds the SMALLEST free block that fits
// Reduces wasted space
// ─────────────────────────────────────────
void allocate_best_fit(int size, const char *label) {
    int best = -1;
    for (int i = 0; i < num_blocks; i++) {
        if (memory[i].is_free && memory[i].size >= size) {
            if (best == -1 || memory[i].size < memory[best].size)
                best = i;
        }
    }

    if (best == -1) {
        printf("[ALLOC-BF] FAILED — Not enough contiguous memory for %d bytes!\n", size);
        return;
    }

    int leftover = memory[best].size - size;
    memory[best].is_free = 0;
    memory[best].size    = size;
    strcpy(memory[best].label, label);

    if (leftover > 0)
        insert_block(best + 1, memory[best].start + size, leftover, 1, "FREE");

    printf("[ALLOC-BF] '%s' allocated %d bytes at start=%d\n",
           label, size, memory[best].start);
}

// ─────────────────────────────────────────
// ALLOCATE — Worst Fit
// Finds the LARGEST free block
// Leaves biggest leftover (useful for future)
// ─────────────────────────────────────────
void allocate_worst_fit(int size, const char *label) {
    int worst = -1;
    for (int i = 0; i < num_blocks; i++) {
        if (memory[i].is_free && memory[i].size >= size) {
            if (worst == -1 || memory[i].size > memory[worst].size)
                worst = i;
        }
    }

    if (worst == -1) {
        printf("[ALLOC-WF] FAILED — Not enough contiguous memory for %d bytes!\n", size);
        return;
    }

    int leftover = memory[worst].size - size;
    memory[worst].is_free = 0;
    memory[worst].size    = size;
    strcpy(memory[worst].label, label);

    if (leftover > 0)
        insert_block(worst + 1, memory[worst].start + size, leftover, 1, "FREE");

    printf("[ALLOC-WF] '%s' allocated %d bytes at start=%d\n",
           label, size, memory[worst].start);
}

// ─────────────────────────────────────────
// FREE — Release a block by label
// Merges with adjacent free blocks
// ─────────────────────────────────────────
void free_block(const char *label) {
    for (int i = 0; i < num_blocks; i++) {
        if (!memory[i].is_free && strcmp(memory[i].label, label) == 0) {
            memory[i].is_free = 1;
            strcpy(memory[i].label, "FREE");
            printf("[FREE] Block '%s' freed (%d bytes released at start=%d)\n",
                   label, memory[i].size, memory[i].start);
            merge_free_blocks();   // Coalesce free blocks
            return;
        }
    }
    printf("[FREE] FAILED — Block '%s' not found!\n", label);
}

// ─────────────────────────────────────────
// MAIN MENU
// ─────────────────────────────────────────
int main() {
    init_memory();

    int choice, size, strategy;
    char label[20];

    while (1) {
        printf("╔══════════════════════════════════════╗\n");
        printf("║      MEMORY ALLOCATOR MENU           ║\n");
        printf("╠══════════════════════════════════════╣\n");
        printf("║  1. Allocate Memory                  ║\n");
        printf("║  2. Free Memory                      ║\n");
        printf("║  3. Display Memory Map               ║\n");
        printf("║  4. Reset Memory                     ║\n");
        printf("║  0. Exit                             ║\n");
        printf("╚══════════════════════════════════════╝\n");
        printf("Choice: ");
        scanf("%d", &choice);

        switch (choice) {

            case 1:
                printf("Enter block label (e.g. A, B, X): ");
                scanf("%s", label);
                printf("Enter size in bytes: ");
                scanf("%d", &size);
                printf("Strategy: 1=First Fit  2=Best Fit  3=Worst Fit: ");
                scanf("%d", &strategy);

                if      (strategy == 1) allocate_first_fit(size, label);
                else if (strategy == 2) allocate_best_fit(size, label);
                else if (strategy == 3) allocate_worst_fit(size, label);
                else    printf("Invalid strategy!\n");
                printf("\n");
                break;

            case 2:
                printf("Enter block label to free: ");
                scanf("%s", label);
                free_block(label);
                printf("\n");
                break;

            case 3:
                display_memory();
                break;

            case 4:
                init_memory();
                printf("[RESET] Memory cleared.\n\n");
                break;

            case 0:
                printf("Exiting...\n");
                return 0;

            default:
                printf("Invalid choice!\n\n");
        }
    }
}
