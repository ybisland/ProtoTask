#include <setjmp.h>
#include <stdio.h>
#include <stdlib.h>

#include "co.h"

typedef co_u8_t (*test_done_fn)(void);
typedef void (*test_idle_fn)(void);

static jmp_buf co_test_jmp;
static test_done_fn co_test_done;
static test_idle_fn co_test_idle;
static unsigned int co_test_idle_calls;
static unsigned int co_test_idle_limit;
static unsigned int co_test_idle_limit_hit;
static unsigned int co_test_checks;
static unsigned int co_test_failures;

#define TEST_ASSERT_TRUE(expr) test_assert_true((expr) != 0, #expr, __LINE__)
#define TEST_ASSERT_FALSE(expr) test_assert_true((expr) == 0, #expr, __LINE__)
#define TEST_ASSERT_U32_EQ(actual, expected) \
    test_assert_u32_eq((unsigned long)(actual), (unsigned long)(expected), #actual, #expected, __LINE__)

static void test_assert_true(int ok, const char *expr, int line)
{
    co_test_checks++;
    if (!ok) {
        co_test_failures++;
        printf("FAIL line %d: expected true: %s\n", line, expr);
    }
}

static void test_assert_u32_eq(unsigned long actual,
                               unsigned long expected,
                               const char *actual_expr,
                               const char *expected_expr,
                               int line)
{
    co_test_checks++;
    if (actual != expected) {
        co_test_failures++;
        printf("FAIL line %d: %s=%lu expected %s=%lu\n",
               line,
               actual_expr,
               actual,
               expected_expr,
               expected);
    }
}

void co_idle_hook(void)
{
    co_test_idle_calls++;

    if ((co_test_done != 0) && (co_test_done() != 0u)) {
        longjmp(co_test_jmp, 1);
    }

    if (co_test_idle != 0) {
        co_test_idle();
    }

    if ((co_test_idle_limit != 0u) &&
        (co_test_idle_calls >= co_test_idle_limit)) {
        co_test_idle_limit_hit = 1u;
        longjmp(co_test_jmp, 1);
    }
}

static void run_scheduler(co_t *tasks,
                          const co_task_func_t *funcs,
                          co_u8_t count,
                          test_done_fn done,
                          test_idle_fn idle,
                          unsigned int idle_limit)
{
    co_test_done = done;
    co_test_idle = idle;
    co_test_idle_calls = 0u;
    co_test_idle_limit = idle_limit;
    co_test_idle_limit_hit = 0u;

    co_init_(tasks, funcs, count);

    if (setjmp(co_test_jmp) == 0) {
        co_run();
        TEST_ASSERT_TRUE(0);
    }

    TEST_ASSERT_FALSE(co_test_idle_limit_hit);
    co_test_done = 0;
    co_test_idle = 0;
}

static void dummy_task(co_t *co)
{
    (void)co;
}

static unsigned int task_decl_define_runs;

CO_TASK_DECLARE_(task_decl_define_task);

CO_TASK_DEFINE(task_decl_define_task)
{
    CO_BEGIN();

    task_decl_define_runs++;

    CO_END();
}

static co_u8_t task_decl_define_done(void)
{
    return (task_decl_define_runs == 1u) ? 1u : 0u;
}

static void test_task_declare_define_macros_create_task_entry(void)
{
    co_t task;
    const co_task_func_t funcs[1] = { task_decl_define_task };

    task_decl_define_runs = 0u;

    run_scheduler(&task, funcs, 1u, task_decl_define_done, 0, 5u);

    TEST_ASSERT_U32_EQ(task_decl_define_runs, 1u);
}

static unsigned int task_define_a_runs;
static unsigned int task_define_b_runs;

static co_u8_t task_define_done(void)
{
    return ((task_define_a_runs == 1u) &&
            (task_define_b_runs == 1u)) ? 1u : 0u;
}

CO_TASK_TABLE_2(task_define_a, task_define_b);

CO_TASK_DEFINE(task_define_a)
{
    CO_BEGIN();

    task_define_a_runs++;

    CO_END();
}

CO_TASK_DEFINE(task_define_b)
{
    CO_BEGIN();

    task_define_b_runs++;

    CO_END();
}

static void test_task_table_macro_initializes_task_table(void)
{
    task_define_a_runs = 0u;
    task_define_b_runs = 0u;
    co_test_done = task_define_done;
    co_test_idle = 0;
    co_test_idle_calls = 0u;
    co_test_idle_limit = 5u;
    co_test_idle_limit_hit = 0u;

    CO_TASK_INIT();

    if (setjmp(co_test_jmp) == 0) {
        co_run();
        TEST_ASSERT_TRUE(0);
    }

    TEST_ASSERT_FALSE(co_test_idle_limit_hit);
    TEST_ASSERT_U32_EQ(CO_TASK_COUNT, 2u);
    TEST_ASSERT_U32_EQ(task_define_a_runs, 1u);
    TEST_ASSERT_U32_EQ(task_define_b_runs, 1u);

    co_test_done = 0;
}

static void test_init_sets_tasks_ready(void)
{
    co_t tasks[2];
    const co_task_func_t funcs[2] = { dummy_task, dummy_task };

    tasks[0].lc = 99u;
    tasks[0].state = 99u;
    tasks[0].wake_tick = 99ul;
    tasks[1] = tasks[0];

    co_init_(tasks, funcs, 2u);

    TEST_ASSERT_U32_EQ(tasks[0].lc, 0u);
    TEST_ASSERT_U32_EQ(tasks[0].state, CO_STATE_READY);
    TEST_ASSERT_U32_EQ(tasks[0].wake_tick, 0ul);
    TEST_ASSERT_U32_EQ(tasks[1].state, CO_STATE_READY);
}

static void test_tick_api(void)
{
    co_t task;
    const co_task_func_t funcs[1] = { dummy_task };

    co_init_(&task, funcs, 1u);

    TEST_ASSERT_U32_EQ(co_now(), 0ul);
    co_tick_inc();
    co_tick_inc();
    TEST_ASSERT_U32_EQ(co_now(), 2ul);
    TEST_ASSERT_U32_EQ(co_get_tick(), 2ul);
}

static void test_tick_expired_wrap(void)
{
    TEST_ASSERT_TRUE(CO_TICK_EXPIRED(5ul, 5ul));
    TEST_ASSERT_TRUE(CO_TICK_EXPIRED(0ul, 0xFFFFFFFFul));
    TEST_ASSERT_FALSE(CO_TICK_EXPIRED(0xFFFFFFFFul, 0ul));
}

static co_u8_t null_run_done(void)
{
    return 1u;
}

static void test_null_init_idles(void)
{
    run_scheduler(0, 0, 0u, null_run_done, 0, 2u);
    TEST_ASSERT_U32_EQ(co_test_idle_calls, 1u);
}

static unsigned int yield_count;
static unsigned int yield_values[3];

static co_u8_t yield_done(void)
{
    return (yield_count == 3u) ? 1u : 0u;
}

static void yield_task(co_t *co)
{
    CO_BEGIN();

    yield_values[yield_count++] = 1u;
    CO_YIELD();

    yield_values[yield_count++] = 2u;
    CO_YIELD();

    yield_values[yield_count++] = 3u;
    CO_END();
}

static void test_yield_resumes_in_order(void)
{
    co_t task;
    const co_task_func_t funcs[1] = { yield_task };

    yield_count = 0u;
    yield_values[0] = 0u;
    yield_values[1] = 0u;
    yield_values[2] = 0u;

    run_scheduler(&task, funcs, 1u, yield_done, 0, 10u);

    TEST_ASSERT_U32_EQ(yield_count, 3u);
    TEST_ASSERT_U32_EQ(yield_values[0], 1u);
    TEST_ASSERT_U32_EQ(yield_values[1], 2u);
    TEST_ASSERT_U32_EQ(yield_values[2], 3u);
}

static unsigned int sleep_done_flag;
static co_tick_t sleep_start_tick;
static co_tick_t sleep_resume_tick;

static co_u8_t sleep_done(void)
{
    return (sleep_done_flag != 0u) ? 1u : 0u;
}

static void idle_tick_once(void)
{
    co_tick_inc();
}

static void sleep_task(co_t *co)
{
    CO_BEGIN();

    sleep_start_tick = co_now();
    CO_SLEEP(5ul);
    sleep_resume_tick = co_now();
    sleep_done_flag = 1u;

    CO_END();
}

static void test_sleep_waits_until_deadline(void)
{
    co_t task;
    const co_task_func_t funcs[1] = { sleep_task };

    sleep_done_flag = 0u;
    sleep_start_tick = 99ul;
    sleep_resume_tick = 99ul;

    run_scheduler(&task, funcs, 1u, sleep_done, idle_tick_once, 10u);

    TEST_ASSERT_U32_EQ(sleep_start_tick, 0ul);
    TEST_ASSERT_U32_EQ(sleep_resume_tick, 5ul);
}

static unsigned int exit_before_end_runs;
static unsigned int exit_after_exit_runs;

static co_u8_t exit_done(void)
{
    return (exit_before_end_runs != 0u) ? 1u : 0u;
}

static void exit_task(co_t *co)
{
    CO_BEGIN();

    exit_before_end_runs++;
    CO_EXIT();
    exit_after_exit_runs++;

    CO_END();
}

static void test_exit_ends_task_immediately(void)
{
    co_t task;
    const co_task_func_t funcs[1] = { exit_task };

    exit_before_end_runs = 0u;
    exit_after_exit_runs = 0u;

    run_scheduler(&task, funcs, 1u, exit_done, 0, 5u);

    TEST_ASSERT_U32_EQ(exit_before_end_runs, 1u);
    TEST_ASSERT_U32_EQ(exit_after_exit_runs, 0u);
}

static unsigned int restart_entry_runs;
static unsigned int restart_after_runs;

static co_u8_t restart_done(void)
{
    return (restart_after_runs != 0u) ? 1u : 0u;
}

static void restart_task(co_t *co)
{
    CO_BEGIN();

    restart_entry_runs++;
    if (restart_entry_runs == 1u) {
        CO_RESTART();
    }

    restart_after_runs++;

    CO_END();
}

static void test_restart_resets_current_task_to_begin(void)
{
    co_t task;
    const co_task_func_t funcs[1] = { restart_task };

    restart_entry_runs = 0u;
    restart_after_runs = 0u;

    run_scheduler(&task, funcs, 1u, restart_done, 0, 8u);

    TEST_ASSERT_U32_EQ(restart_entry_runs, 2u);
    TEST_ASSERT_U32_EQ(restart_after_runs, 1u);
}

static unsigned int wait_flag;
static unsigned int wait_until_done_flag;
static unsigned int wait_until_checks;
static co_tick_t wait_until_resume_tick;

static co_u8_t wait_until_done(void)
{
    return (wait_until_done_flag != 0u) ? 1u : 0u;
}

static co_u8_t wait_until_condition(void)
{
    wait_until_checks++;
    return (wait_flag != 0u) ? 1u : 0u;
}

static void idle_tick_and_set_wait_flag_at_5(void)
{
    co_tick_inc();
    if (co_now() == 5ul) {
        wait_flag = 1u;
    }
}

static void wait_until_task(co_t *co)
{
    CO_BEGIN();

    CO_WAIT_UNTIL(wait_until_condition() != 0u, 3ul);
    wait_until_resume_tick = co_now();
    wait_until_done_flag = 1u;

    CO_END();
}

static void test_wait_until_uses_polling_period(void)
{
    co_t task;
    const co_task_func_t funcs[1] = { wait_until_task };

    wait_flag = 0u;
    wait_until_done_flag = 0u;
    wait_until_checks = 0u;
    wait_until_resume_tick = 99ul;

    run_scheduler(&task, funcs, 1u, wait_until_done, idle_tick_and_set_wait_flag_at_5, 10u);

    TEST_ASSERT_U32_EQ(wait_until_done_flag, 1u);
    TEST_ASSERT_U32_EQ(wait_until_resume_tick, 6ul);
    TEST_ASSERT_U32_EQ(wait_until_checks, 3u);
    TEST_ASSERT_TRUE(co_test_idle_calls > 0u);
}

static unsigned int wait_while_flag;
static unsigned int wait_while_done_flag;
static unsigned int wait_while_checks;
static co_tick_t wait_while_resume_tick;

static co_u8_t wait_while_done(void)
{
    return (wait_while_done_flag != 0u) ? 1u : 0u;
}

static co_u8_t wait_while_condition(void)
{
    wait_while_checks++;
    return (wait_while_flag != 0u) ? 1u : 0u;
}

static void idle_tick_and_clear_wait_while_flag_at_3(void)
{
    co_tick_inc();
    if (co_now() == 3ul) {
        wait_while_flag = 0u;
    }
}

static void wait_while_task(co_t *co)
{
    CO_BEGIN();

    CO_WAIT_WHILE(wait_while_condition() != 0u, 2ul);
    wait_while_resume_tick = co_now();
    wait_while_done_flag = 1u;

    CO_END();
}

static void test_wait_while_uses_polling_period(void)
{
    co_t task;
    const co_task_func_t funcs[1] = { wait_while_task };

    wait_while_flag = 1u;
    wait_while_done_flag = 0u;
    wait_while_checks = 0u;
    wait_while_resume_tick = 99ul;

    run_scheduler(&task, funcs, 1u, wait_while_done, idle_tick_and_clear_wait_while_flag_at_3, 10u);

    TEST_ASSERT_U32_EQ(wait_while_done_flag, 1u);
    TEST_ASSERT_U32_EQ(wait_while_resume_tick, 4ul);
    TEST_ASSERT_U32_EQ(wait_while_checks, 3u);
    TEST_ASSERT_TRUE(co_test_idle_calls > 0u);
}

static void run_test(const char *name, void (*fn)(void))
{
    unsigned int failures_before;

    failures_before = co_test_failures;
    printf("RUN %s\n", name);
    fn();

    if (co_test_failures == failures_before) {
        printf("OK  %s\n", name);
    }
}

int main(void)
{
    run_test("init sets tasks ready", test_init_sets_tasks_ready);
    run_test("task declare and define macros create task entry", test_task_declare_define_macros_create_task_entry);
    run_test("task table macro initializes task table", test_task_table_macro_initializes_task_table);
    run_test("tick api", test_tick_api);
    run_test("tick expired wrap", test_tick_expired_wrap);
    run_test("null init idles", test_null_init_idles);
    run_test("yield resumes in order", test_yield_resumes_in_order);
    run_test("sleep waits until deadline", test_sleep_waits_until_deadline);
    run_test("exit ends task immediately", test_exit_ends_task_immediately);
    run_test("restart resets current task", test_restart_resets_current_task_to_begin);
    run_test("wait until uses polling period", test_wait_until_uses_polling_period);
    run_test("wait while uses polling period", test_wait_while_uses_polling_period);

    printf("SUMMARY checks=%u failures=%u\n", co_test_checks, co_test_failures);

    return (co_test_failures == 0u) ? EXIT_SUCCESS : EXIT_FAILURE;
}
