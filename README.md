# Co8051

Co8051 is a lightweight, stackless coroutine framework designed for resource-constrained 8051 MCUs.

## Features
- Written in standard C89, targeting Keil C51 (SDCC support planned for future releases)
- Protothread-style coroutines implemented via the `switch`/`case __LINE__` mechanism
- Fixed 1ms system tick
- All resources and tasks are statically allocated
- Static cooperative scheduling
- Supports yield, sleep, and periodic condition waiting
- Supports an idle hook for low-power mode entry

## Task Usage

All tasks are static defined. Macros are provided to help to define and init tasks:

|macros|notes|
|---|---|
| CO_TASK_DEFINE(name)       | Typically used in source file to define task body.|
| CO_BEGIN()                 | Marks the start of a task body.|
| CO_END()                   | Marks the end of a task body.|
| CO_TASK_TABLE_n(...)       | Defines the task table used by the scheduler, where `n` is the number of tasks (ranging from 1 to 10).  <br>  Task order in the table determines priority: the scheduler scans and excutes tasks sequentially from first to last on each iteration. |
| CO_TASK_INIT()             | Initializes all tasks in the table. Both `CO_TASK_INIT()` and `CO_TASK_TABLE_n()` must be placed in the same source file. |

```c
/* led_task.c */
CO_TASK_DEFINE(led_task)
{
    CO_BEGIN();
    /* ... */
    CO_END();
}

/* uart_task.c */
CO_TASK_DEFINE(uart_task)
{
    CO_BEGIN();
    /* ... */
    CO_END();
}

/* app_tasks.c */
// The CO_TASK_TABLE_n macro declares task names internally,
// so no prior declaration of task names is required here.
CO_TASK_TABLE_2(led_task, uart_task); 

void app_init(void)
{
    CO_TASK_INIT();
}

/* main.c */
void main(void)
{
    board_init();
    app_init();
    co_run(); // start scheduling and never return
}
```

## Coroutine Primitives

Basic API:

- `CO_YIELD()`: Yields control back to the scheduler; execution resumes on the next scheduling cycle.
- `CO_SLEEP(ms)`: Blocks the task for the specified number of milliseconds, based on the 1ms system tick.
- `CO_WAIT_UNTIL(expr, poll_ms)`: Waits until the given expression evaluates to true, polling at intervals of `poll_ms` ticks.
- `CO_WAIT_WHILE(expr, poll_ms)`: Waits while the given expression remains true, polling at intervals of `poll_ms` ticks.
- `CO_EXIT()`: Terminates the current task permanently.
- `CO_RESTART()`: Restarts the current task from the `CO_BEGIN()` marker.

`CO_EXIT()` and `CO_RESTART()` are intended to be called from within the current task only, not from other tasks.

Restrictions:

- Do not put `CO_YIELD`, `CO_SLEEP`, or `CO_WAIT_*` inside a user `switch`.
- If a value is still needed after `CO_YIELD`, `CO_SLEEP`, or `CO_WAIT_*`, do not store it in a normal local variable. Store such values as `static` variables inside the task, or as module-level variables.

## System Tick

The system tick of Co8051 is designed as 1ms. It is stored as `co_tick_t`(aka. `uint32_t`) and is wraparound. Therefore, a single wait interval must be less than the half of `co_tick_t` range (`UINT32_MAX / 2`). 

For correct deadline comparison, any tick interval must be less than half the range of `co_tick_t` (i.e., `UINT32_MAX / 2`).

Deadline comparisons use:

```c
CO_TICK_EXPIRED(now, deadline)
```

Getting now tick use:
```c
co_tick_t co_now();
co_tick_t co_get_tick() // the alias of co_now()
```

## Idle Hook

`co_run()` implements a super-loop scheduler. It cooperatively executes all ready tasks until none are pending, then invokes `co_idle_hook()` to allow entry into low-power mode.

Applications may supply their own low-power implementation, or link `ports/co_idle_default.c` for an empty default hook (which does not enter low-power mode).

## Port

Timer0 is used as systick for conveniounce. It must be configured to generate a 1ms timer interrupt, and `co_tick_inc()` shall be called from within the ISR.

Example Timer0 configurations are provided under:
- `ports/soc_mcu/`: SinOne 32MHz 1T 8051 MCU
