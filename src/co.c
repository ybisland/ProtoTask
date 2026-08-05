#include "co.h"

static co_t CO_DATA *co_tasks;
static const co_task_func_t CO_CODE *co_funcs;
static co_u8_t co_count;

static volatile co_tick_t co_tick;

void co_reset_(co_t *co)
{
    co->lc = 0u;
    co->state = CO_STATE_READY;
    co->wake_tick = 0ul;
}

void co_init_(co_t CO_DATA *tasks,
              const co_task_func_t CO_CODE *funcs,
              co_u8_t count)
{
    co_u8_t i;

    co_tasks = tasks;
    co_funcs = funcs;
    co_count = count;
    co_tick = 0ul;

    if ((tasks == 0) || (funcs == 0) || (count == 0u)) {
        co_tasks = 0;
        co_funcs = 0;
        co_count = 0u;
        return;
    }

    for (i = 0u; i < count; i++) {
        co_reset_(&tasks[i]);
    }
}

void co_tick_inc(void)
{
    co_tick++;
}

co_tick_t co_now(void)
{
    co_tick_t now;
    CO_CRITICAL_DECLARE();

    CO_CRITICAL_ENTER();
    now = co_tick;
    CO_CRITICAL_EXIT();

    return now;
}

void co_sleep_(co_t *co, co_tick_t ms)
{
    co->wake_tick = co_now() + ms;
    co->state = CO_STATE_WAITING;
}

void co_end_(co_t *co)
{
    if (co != 0) {
        co->lc = 0u;
        co->state = CO_STATE_ENDED;
        co->wake_tick = 0ul;
    }
}

static void co_make_ready(co_t *co)
{
    co->state = CO_STATE_READY;
    co->wake_tick = 0ul;
}

static co_u8_t co_is_ready(co_t *co)
{
    co_tick_t now;

    if (co->state == CO_STATE_READY) {
        return 1u;
    }

    if (co->state == CO_STATE_ENDED) {
        return 0u;
    }

    now = co_now();
    if (CO_TICK_EXPIRED(now, co->wake_tick)) {
        co_make_ready(co);
        return 1u;
    }

    return 0u;
}

void co_run(void)
{
    co_u8_t i;
    co_u8_t ran;
    co_t *co;

    for (;;) {
        /* Run ready tasks until one full scan runs nothing. */
        do {
            ran = 0u;
            for (i = 0u; i < co_count; i++) {
                co = &co_tasks[i];

                if (co_is_ready(co) != 0u) {
                    co_funcs[i](co);
                    ran = 1u;
                }
            }
        } while (ran != 0u);

        /* Run idle task while no tasks are ready */
        co_idle_hook();
    }
}
