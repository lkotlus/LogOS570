#include "process.h"

#include "config.h"
#include "fs/file.h"
#include "kernel.h"
#include "memory/heap/kheap.h"
#include "memory/memory.h"
#include "memory/paging/paging.h"
#include "status.h"
#include "string/string.h"
#include "task/task.h"
#include "task/resource.h"

static struct process* processes[LOGOS_MAX_PROCESSES] = {};

static void process_init(struct process* process) {
  memset(process, 0, sizeof(struct process));
}

// STUDENT CHANGE: modified follows the current task instead of a global
struct process* process_current() {
  struct task* task = task_current();
  return task ? task->process : 0;
}

// STUDENT CHANGE: Free a process and its task, works as either exit 
// (from running process) or kill (from another process/the kernel)
void process_terminate(struct process* process, int status) {
  struct task* task = process->task;

  print("  [T");
  print_int(process->id);
  print(" exited with status ");
  print_int(status);
  print("]\n");

  resource_cancel_wait(task);
  resource_release_all(task);

  processes[process->id] = 0;
  task_free(task);
  kfree(process->ptr);
  kfree(process->stack);
  kfree(process);
}

struct process* process_get(int process_id) {
  if (process_id < 0 || process_id >= LOGOS_MAX_PROCESSES) {
    return NULL;
  }
  return processes[process_id];
}

static int process_load_binary(const char* filename, struct process* process) {
  int res = 0;
  int fd = fopen(filename, "r");

  if (!fd) {
    res = -EIO;
    goto out;
  }

  struct file_stat stat;
  res = fstat(fd, &stat);

  if (res != LOGOS_ALL_OK) {
    goto out;
  }
  void* program_data_ptr = kzalloc(stat.filesize);
  if (!program_data_ptr) {
    res = -ENOMEM;
    goto out;
  }
  if (fread(program_data_ptr, stat.filesize, 1, fd) != 1) {
    res = -EIO;
    goto out;
  }

  process->ptr = program_data_ptr;
  process->size = stat.filesize;

out:
  fclose(fd);
  return res;
}

static int process_load_data(const char* filename, struct process* process) {
  int res = 0;
  res = process_load_binary(filename, process);
  return res;
}

int process_map_binary(struct process* process) {
  return paging_map_to(
      process->task->page_directory, (void*)LOGOS_PROGRAM_VIRTUAL_ADDRESS,
      process->ptr, paging_align_address(process->ptr + process->size),
      PAGING_IS_PRESENT | PAGING_ACCESS_FROM_ALL | PAGING_IS_WRITEABLE);
}

int process_map_memory(struct process* process) {
  int res = 0;
  res = process_map_binary(process);
  if (res < 0) {
    goto out;
  }
  paging_map_to(
      process->task->page_directory,
      (void*)LOGOS_PROGRAM_VIRTUAL_STACK_ADDRESS_END, process->stack,
      paging_align_address(process->stack + LOGOS_USER_PROGRAM_STACK_SIZE),
      PAGING_IS_PRESENT | PAGING_ACCESS_FROM_ALL | PAGING_IS_WRITEABLE);
out:
  return res;
}

// STUDENT CHANGE: fixed the ISERR check
int process_load_for_slot(const char* filename, struct process** process,
                          int process_slot) {
  int res = 0;
  struct task* task = 0;
  struct process* _process;
  void* program_stack_ptr = 0;
  if (process_get(process_slot) != 0) {
    res = -EISTKN;
    goto out;
  }

  _process = kzalloc(sizeof(struct process));

  if (!_process) {
    res = -ENOMEM;
    goto out;
  }

  process_init(_process);
  res = process_load_data(filename, _process);

  if (res < 0) {
    goto out;
  }

  program_stack_ptr = kzalloc(LOGOS_USER_PROGRAM_STACK_SIZE);

  if (!program_stack_ptr) {
    res = -ENOMEM;
    goto out;
  }

  strncpy(_process->filename, filename, sizeof(_process->filename));
  _process->stack = program_stack_ptr;
  _process->id = process_slot;
  task = task_new(_process);

  if (ISERR(task)) {
    res = ERROR_I(task);
    goto out;
  }

  _process->task = task;
  res = process_map_memory(_process);

  if (res < 0) {
    goto out;
  }

  *process = _process;
  processes[process_slot] = _process;

out:
  if (ISERR(res)) {
    if (_process && _process->task) {
      task_free(_process->task);
    }
  }
  return res;
}

int process_get_free_slot() {
  for (int i = 0; i < LOGOS_MAX_PROCESSES; i++) {
    if (processes[i] == 0) return i;
  }
  return -EISTKN;
}

int process_load(const char* filename, struct process** process) {
  int res = 0;
  int process_slot = process_get_free_slot();

  if (process_slot < 0) {
    res = -EISTKN;
    goto out;
  }

  res = process_load_for_slot(filename, process, process_slot);

out:
  return res;
}
