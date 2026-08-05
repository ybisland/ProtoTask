#ifndef CO_H
#define CO_H

#include "co_compiler.h"

typedef unsigned char co_u8_t;
typedef unsigned int co_u16_t;
typedef unsigned long co_u32_t;
typedef co_u32_t co_tick_t;
typedef signed long co_stick_t;

typedef struct co co_t;

/*
 * Coroutine task entry.
 *
 * The task parameter name must be `co_t* co`. Macros intentionally refer to
 * `co`.
 */
typedef void (*co_task_func_t)(co_t *co);

/* Define a coroutine task. The generated function has external linkage. */
#define CO_TASK_DEFINE(name) void name(co_t *co)

#define CO_STATE_READY    0u
#define CO_STATE_WAITING  1u
#define CO_STATE_ENDED    2u

/*
 * Internal scheduler initialization helper.
 *
 * Normal applications should use CO_TASK_TABLE_N() and CO_TASK_INIT().
 * This trailing-underscore API remains visible so the macro layer can call it.
 */
void co_init_(co_t CO_DATA *tasks,
              const co_task_func_t CO_CODE *funcs,
              co_u8_t count);
void co_sleep_(co_t *co, co_tick_t ms);
void co_end_(co_t *co);
void co_reset_(co_t *co);

/*
 * Coroutine control block.
 *
 * User code owns the storage, usually via CO_TASK_TABLE_N().
 * Fields are visible so macros and small 8051 projects can stay lightweight;
 * application code should treat them as scheduler-owned.
 */
struct co {
    co_u16_t lc;
    co_u8_t state;
    co_tick_t wake_tick;
};

/*
 * Wrap-safe deadline check.
 *
 * This is valid only when the distance between now and deadline is less than 
 * half of the co_tick_t unsigned range(UINT32_MAX/2).
 */
#define CO_TICK_EXPIRED(now, deadline)                                         \
    ((co_stick_t)((co_tick_t)(now) - (co_tick_t)(deadline)) >= 0)

/* Return a critical-section protected snapshot of the current system tick. */
co_tick_t co_now(void);

/* Return a critical-section protected snapshot of the current system tick. */
#define co_get_tick() co_now()

/* Run the cooperative scheduler forever. */
void co_run(void);

/* Increment the 1ms system tick. Intended to be called from a timer ISR. */
void co_tick_inc(void);

/*
 * User-provided idle hook.
 *
 * The scheduler calls this when no task is ready. Applications may enter a
 * low-power mode here. The hook is not a coroutine and must return.
 */
void co_idle_hook(void);

/* Start a coroutine body. */
#define CO_BEGIN()                                                             \
    switch ((co)->lc) {                                                        \
    case 0:

/* End a coroutine body. */
#define CO_END()                                                               \
    }                                                                          \
    co_end_((co));                                                             \
    return

/* Yield once. */
#define CO_YIELD()                                                             \
    do {                                                                       \
        (co)->lc = __LINE__;                                                   \
        return;                                                                \
    case __LINE__:;                                                            \
    } while (0)

/* Sleep for ms scheduler ticks. */
#define CO_SLEEP(ms)                                                           \
    do {                                                                       \
        co_sleep_((co), (ms));                                                 \
        (co)->lc = __LINE__;                                                   \
        return;                                                                \
    case __LINE__:;                                                            \
    } while (0)

/*
 * Wait until expr is true, checking once every poll_ms scheduler ticks.
 *
 * poll_ms shall be greater than 0. While waiting, the task sleeps and the
 * scheduler may enter co_idle_hook().
 */
#define CO_WAIT_UNTIL(expr, poll_ms)                                           \
    do {                                                                       \
        (co)->lc = __LINE__;                                                   \
    case __LINE__:                                                             \
        if (!(expr)) {                                                         \
            co_sleep_((co), (poll_ms));                                        \
            return;                                                            \
        }                                                                      \
    } while (0)

/*
 * Wait while expr is true, checking once every poll_ms scheduler ticks.
 *
 * poll_ms shall be greater than 0. While waiting, the task sleeps and the
 * scheduler may enter co_idle_hook().
 */
#define CO_WAIT_WHILE(expr, poll_ms) CO_WAIT_UNTIL(!(expr), (poll_ms))

/* End the current coroutine before reaching CO_END(). */
#define CO_EXIT()                                                              \
    do {                                                                       \
        co_end_((co));                                                         \
        return;                                                                \
    } while (0)

/* Reset the current coroutine and resume later from CO_BEGIN(). */
#define CO_RESTART()                                                           \
    do {                                                                       \
        co_reset_((co));                                                       \
        return;                                                                \
    } while (0)

/* Declare a coroutine task implemented in another module. */
#define CO_TASK_DECLARE_(name) void name(co_t *co)

/* Define a task table with 1 task. */
#define CO_TASK_TABLE_1(t0)                                                    \
    CO_TASK_DECLARE_(t0);                                                      \
    enum { CO_TASK_COUNT = 1u };                                               \
    static co_t CO_DATA co_tasks_[CO_TASK_COUNT];                              \
    static const co_task_func_t CO_CODE co_task_funcs_[CO_TASK_COUNT] = {(t0)}

/* Define a task table with 2 tasks. */
#define CO_TASK_TABLE_2(t0, t1)                                                \
    CO_TASK_DECLARE_(t0);                                                      \
    CO_TASK_DECLARE_(t1);                                                      \
    enum { CO_TASK_COUNT = 2u };                                               \
    static co_t CO_DATA co_tasks_[CO_TASK_COUNT];                              \
    static const co_task_func_t CO_CODE co_task_funcs_[CO_TASK_COUNT] = {(t0), \
                                                                         (t1)}

/* Define a task table with 3 tasks. */
#define CO_TASK_TABLE_3(t0, t1, t2)                                            \
    CO_TASK_DECLARE_(t0);                                                      \
    CO_TASK_DECLARE_(t1);                                                      \
    CO_TASK_DECLARE_(t2);                                                      \
    enum { CO_TASK_COUNT = 3u };                                               \
    static co_t CO_DATA co_tasks_[CO_TASK_COUNT];                              \
    static const co_task_func_t CO_CODE co_task_funcs_[CO_TASK_COUNT] = {      \
        (t0), (t1), (t2)}

/* Define a task table with 4 tasks. */
#define CO_TASK_TABLE_4(t0, t1, t2, t3)                                        \
    CO_TASK_DECLARE_(t0);                                                      \
    CO_TASK_DECLARE_(t1);                                                      \
    CO_TASK_DECLARE_(t2);                                                      \
    CO_TASK_DECLARE_(t3);                                                      \
    enum { CO_TASK_COUNT = 4u };                                               \
    static co_t CO_DATA co_tasks_[CO_TASK_COUNT];                              \
    static const co_task_func_t CO_CODE co_task_funcs_[CO_TASK_COUNT] = {      \
        (t0), (t1), (t2), (t3)}

/* Define a task table with 5 tasks. */
#define CO_TASK_TABLE_5(t0, t1, t2, t3, t4)                                    \
    CO_TASK_DECLARE_(t0);                                                      \
    CO_TASK_DECLARE_(t1);                                                      \
    CO_TASK_DECLARE_(t2);                                                      \
    CO_TASK_DECLARE_(t3);                                                      \
    CO_TASK_DECLARE_(t4);                                                      \
    enum { CO_TASK_COUNT = 5u };                                               \
    static co_t CO_DATA co_tasks_[CO_TASK_COUNT];                              \
    static const co_task_func_t CO_CODE co_task_funcs_[CO_TASK_COUNT] = {      \
        (t0), (t1), (t2), (t3), (t4)}

/* Define a task table with 6 tasks. */
#define CO_TASK_TABLE_6(t0, t1, t2, t3, t4, t5)                                \
    CO_TASK_DECLARE_(t0);                                                      \
    CO_TASK_DECLARE_(t1);                                                      \
    CO_TASK_DECLARE_(t2);                                                      \
    CO_TASK_DECLARE_(t3);                                                      \
    CO_TASK_DECLARE_(t4);                                                      \
    CO_TASK_DECLARE_(t5);                                                      \
    enum { CO_TASK_COUNT = 6u };                                               \
    static co_t CO_DATA co_tasks_[CO_TASK_COUNT];                              \
    static const co_task_func_t CO_CODE co_task_funcs_[CO_TASK_COUNT] = {      \
        (t0), (t1), (t2), (t3), (t4), (t5)}

/* Define a task table with 7 tasks. */
#define CO_TASK_TABLE_7(t0, t1, t2, t3, t4, t5, t6)                            \
    CO_TASK_DECLARE_(t0);                                                      \
    CO_TASK_DECLARE_(t1);                                                      \
    CO_TASK_DECLARE_(t2);                                                      \
    CO_TASK_DECLARE_(t3);                                                      \
    CO_TASK_DECLARE_(t4);                                                      \
    CO_TASK_DECLARE_(t5);                                                      \
    CO_TASK_DECLARE_(t6);                                                      \
    enum { CO_TASK_COUNT = 7u };                                               \
    static co_t CO_DATA co_tasks_[CO_TASK_COUNT];                              \
    static const co_task_func_t CO_CODE co_task_funcs_[CO_TASK_COUNT] = {      \
        (t0), (t1), (t2), (t3), (t4), (t5), (t6)}

/* Define a task table with 8 tasks. */
#define CO_TASK_TABLE_8(t0, t1, t2, t3, t4, t5, t6, t7)                        \
    CO_TASK_DECLARE_(t0);                                                      \
    CO_TASK_DECLARE_(t1);                                                      \
    CO_TASK_DECLARE_(t2);                                                      \
    CO_TASK_DECLARE_(t3);                                                      \
    CO_TASK_DECLARE_(t4);                                                      \
    CO_TASK_DECLARE_(t5);                                                      \
    CO_TASK_DECLARE_(t6);                                                      \
    CO_TASK_DECLARE_(t7);                                                      \
    enum { CO_TASK_COUNT = 8u };                                               \
    static co_t CO_DATA co_tasks_[CO_TASK_COUNT];                              \
    static const co_task_func_t CO_CODE co_task_funcs_[CO_TASK_COUNT] = {      \
        (t0), (t1), (t2), (t3), (t4), (t5), (t6), (t7)}

/* Define a task table with 9 tasks. */
#define CO_TASK_TABLE_9(t0, t1, t2, t3, t4, t5, t6, t7, t8)                    \
    CO_TASK_DECLARE_(t0);                                                      \
    CO_TASK_DECLARE_(t1);                                                      \
    CO_TASK_DECLARE_(t2);                                                      \
    CO_TASK_DECLARE_(t3);                                                      \
    CO_TASK_DECLARE_(t4);                                                      \
    CO_TASK_DECLARE_(t5);                                                      \
    CO_TASK_DECLARE_(t6);                                                      \
    CO_TASK_DECLARE_(t7);                                                      \
    CO_TASK_DECLARE_(t8);                                                      \
    enum { CO_TASK_COUNT = 9u };                                               \
    static co_t CO_DATA co_tasks_[CO_TASK_COUNT];                              \
    static const co_task_func_t CO_CODE co_task_funcs_[CO_TASK_COUNT] = {      \
        (t0), (t1), (t2), (t3), (t4), (t5), (t6), (t7), (t8)}

/* Define a task table with 10 tasks. */
#define CO_TASK_TABLE_10(t0, t1, t2, t3, t4, t5, t6, t7, t8, t9)               \
    CO_TASK_DECLARE_(t0);                                                      \
    CO_TASK_DECLARE_(t1);                                                      \
    CO_TASK_DECLARE_(t2);                                                      \
    CO_TASK_DECLARE_(t3);                                                      \
    CO_TASK_DECLARE_(t4);                                                      \
    CO_TASK_DECLARE_(t5);                                                      \
    CO_TASK_DECLARE_(t6);                                                      \
    CO_TASK_DECLARE_(t7);                                                      \
    CO_TASK_DECLARE_(t8);                                                      \
    CO_TASK_DECLARE_(t9);                                                      \
    enum { CO_TASK_COUNT = 10u };                                              \
    static co_t CO_DATA co_tasks_[CO_TASK_COUNT];                              \
    static const co_task_func_t CO_CODE co_task_funcs_[CO_TASK_COUNT] = {      \
        (t0), (t1), (t2), (t3), (t4), (t5), (t6), (t7), (t8), (t9)}

/* Initialize all defined tasks. */
#define CO_TASK_INIT() \
    co_init_(co_tasks_, co_task_funcs_, (co_u8_t)CO_TASK_COUNT)

#endif
