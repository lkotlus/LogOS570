#include "kernel.h"

#include <stddef.h>
#include <stdint.h>

#include "config.h"
#include "disk/disk.h"
#include "disk/streamer.h"
#include "fs/file.h"
#include "fs/pparser.h"
#include "gdt/gdt.h"
#include "idt/idt.h"
#include "isr80h/isr80h.h"
#include "keyboard/keyboard.h"
#include "memory/heap/kheap.h"
#include "memory/memory.h"
#include "memory/paging/paging.h"
#include "status.h"
#include "string/string.h"
#include "task/process.h"
#include "task/task.h"
#include "task/tss.h"
#include "task/resource.h"

uint16_t* video_mem = 0;
uint16_t terminal_row = 0;
uint16_t terminal_col = 0;

static struct paging_4gb_chunk* kernel_chunk = 0;

struct tss tss;
struct gdt gdt_real[LOGOS_TOTAL_GDT_SEGMENTS];
struct gdt_structured gdt_structured[LOGOS_TOTAL_GDT_SEGMENTS] = {
    {.base = 0x00, .limit = 0x00, .type = 0x00},        // Null segment
    {.base = 0x00, .limit = 0xffffffff, .type = 0x9a},  // Kernel code segment
    {.base = 0x00, .limit = 0xffffffff, .type = 0x92},  // Kernel data segment
    {.base = 0x00, .limit = 0xffffffff, .type = 0xf8},  // User code segment
    {.base = 0x00, .limit = 0xffffffff, .type = 0xf2},  // User data segment
    {.base = (uint32_t)&tss, .limit = sizeof(tss), .type = 0xE9}  // TSS Segment
};

uint16_t terminal_make_char(char c, char colour) { return (colour << 8) | c; }

void terminal_putchar(int x, int y, char c, char colour) {
  video_mem[(y * VGA_WIDTH) + x] = terminal_make_char(c, colour);
}

// STUDENT CHANGE: Move all rows up by one (thus removing the top),
// blank the bottom row.
static void terminal_scroll() {
  for (int y = 1; y < VGA_HEIGHT; y++) {
    for (int x = 0; x < VGA_WIDTH; x++) {
      video_mem[((y - 1) * VGA_WIDTH) + x] = video_mem[(y * VGA_WIDTH) + x];
    }
  }
  for (int x = 0; x < VGA_WIDTH; x++) {
    terminal_putchar(x, VGA_HEIGHT - 1, ' ', 0);
  }
  terminal_row = VGA_HEIGHT - 1;
}

// STUDENT_CHANGE: scroll if necessary
void terminal_writechar(char c, char colour) {
  if (c == '\n') {
    terminal_row += 1;
    terminal_col = 0;
  } else {
    terminal_putchar(terminal_col, terminal_row, c, colour);
    terminal_col += 1;

    if (terminal_col >= VGA_WIDTH) {
      terminal_col = 0;
      terminal_row += 1;
    }
  }

  if (terminal_row >= VGA_HEIGHT) {
    terminal_scroll();
  }
}

void terminal_initialize() {
  video_mem = (uint16_t*)(0xB8000);
  terminal_row = 0;
  terminal_col = 0;

  for (int y = 0; y < VGA_HEIGHT; y++) {
    for (int x = 0; x < VGA_WIDTH; x++) {
      terminal_putchar(x, y, ' ', 0);
    }
  }
}

void print(const char* str) {
  size_t len = strlen(str);

  for (int i = 0; i < len; i++) {
    terminal_writechar(str[i], 15);
  }
}

void print_int(int value) {
  char buf[12];
  int i = sizeof(buf) - 1;
  unsigned int n = value < 0 ? -(unsigned int)value : (unsigned int)value;

  buf[i] = 0;
  do {
    buf[--i] = '0' + (n % 10);
    n /= 10;
  } while (n);
  if (value < 0) {
    buf[--i] = '-';
  }
  print(&buf[i]);
}

void panic(const char* msg) {
  print(msg);
  for (;;) {
  }
}

void kernel_page() {
  kernel_registers();
  paging_switch(kernel_chunk);
}

// STUDENT CHANGE: add scenario struct
struct scenario {
  const char* name;
  const char* path;
  int copies;
  int capacities[LOGOS_MAX_RESOURCES];  // 0 = default of 1 (a mutex)
};

static struct scenario scenarios[] = {
    {"control", "0:/control.bin", 3, {}},
    {"abba", "0:/abba.bin", 2, {}},
    {"racy", "0:/racy.bin", 2, {}},
    {"spinny", "0:/spinny.bin", 2, {}},
    {"philo", "0:/philo.bin", 5, {}},
    {"exitlock", "0:/exitlock.bin", 3, {}},
    {"pool", "0:/pool.bin", 3, {[0] = 3}},
    {"safecycle", "0:/safecy.bin", 3, {[0] = 2}},
};

static void load_scenario(int index) {
  struct scenario* scenario = &scenarios[index];

  print("Scenario: ");
  print(scenario->name);
  print("\n");

  for (int id = 0; id < LOGOS_MAX_RESOURCES; id++) {
    int capacity = scenario->capacities[id];
    resource_set_capacity(id, capacity > 0 ? capacity : 1);
  }

  for (int i = 0; i < scenario->copies; i++) {
    struct process* process = 0;
    if (process_load(scenario->path, &process) != LOGOS_ALL_OK) {
      panic("Failed to load scenario program\n");
    }
  }
}

// STUDENT CHANGE: now loads the deadlocking scenario
void kernel_main() {
  // Terminal
  terminal_initialize();

  memset(gdt_real, 0x00, sizeof(gdt_real));
  gdt_structured_to_gdt(gdt_real, gdt_structured, LOGOS_TOTAL_GDT_SEGMENTS);
  gdt_load(gdt_real, sizeof(gdt_real));

  // Init things :)
  kheap_init();
  fs_init();
  disk_search_and_init();
  idt_init();

  memset(&tss, 0x00, sizeof(tss));
  tss.esp0 = 0x600000;
  tss.ss0 = KERNEL_DATA_SELECTOR;
  tss_load(0x28);

  print("\"In the beginning was the Word\"\n\n");

  // Paging setup
  kernel_chunk = paging_new_4gb(PAGING_IS_WRITEABLE | PAGING_IS_PRESENT |
                                PAGING_ACCESS_FROM_ALL);
  paging_switch(kernel_chunk);

  // Enable things
  enable_paging();

  isr80h_register_commands();

  keyboard_init();

  load_scenario(LOGOS_SCENARIO);

  timer_init(LOGOS_TIMER_HZ);

  task_run_first_ever_task();

  for (;;) {
  }
}
