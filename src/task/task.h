#ifndef TASK_H
#define TASK_H

#include <stdint.h>
#include "config.h"
#include "memory/paging/paging.h"

struct registers {
  uint32_t edi;
  uint32_t esi;
  uint32_t ebp;
  uint32_t ebx;
  uint32_t edx;
  uint32_t ecx;
  uint32_t eax;
  uint32_t ip;
  uint32_t cs;
  uint32_t flags;
  uint32_t esp;
  uint32_t ss;
};

struct process;
struct interrupt_frame;

// STUDENT CHANGE: add task state enum
enum task_state {
  TASK_READY = 0, // Waiting its turn for the CPU (can run)
  TASK_RUNNING,   // Currently on the CPU
  TASK_SLEEPING,  // Waiting for the for the counter to reach wake_tick
  TASK_BLOCKED    // Waiting on a resource
};

// STUDENT CHANGE: added state, wake_tick, held[], waiting_on, and waiting_count
struct task {
  struct paging_4gb_chunk* page_directory;
  struct registers registers;
  struct process* process;
  enum task_state state;
  uint32_t wake_tick;
  int held[LOGOS_MAX_RESOURCES];
  int waiting_on;
  int waiting_count;
  struct task* next;
  struct task* prev;
};

struct task* task_new(struct process* process);
struct task* task_current();
struct task* task_get_next();
int task_free(struct task* task);
void task_return(struct registers* regs);
void restore_general_purpose_registers(struct registers* regs);
void user_registers();
int task_switch(struct task* task);
int task_page();
void task_run_first_ever_task();
void task_current_save_state(struct interrupt_frame* frame);
int copy_string_from_task(struct task* task, void* virtual, void* phys,
                          int max);
void* task_get_stack_item(struct task* task, int index);
int task_page_task(struct task* task);

// Scheduler
void task_next();
void task_tick();
uint32_t task_get_ticks();
void task_sleep_current(uint32_t ticks);
void task_idle_wait();

#endif
