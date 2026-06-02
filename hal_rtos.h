#ifndef HAL_RTOS_H_
#define HAL_RTOS_H_

#include <stdint.h>

//#define CTX_SWITCH_TEST_ENABLE
#define CTX_SWITCH_ITERATIONS 1000

typedef struct {
	uint64_t time_before_yield;
	uint64_t time_at_entry;
	int measurement_ready;
} ctx_switch_params_t;

void ctx_switch_test(void);

/////////////////////////////

//#define IRQ_LATENCY_TEST_ENABLE
#define IRQ_LATENCY_ITERATIONS 1000
#define IRQ_LATENCY_TIMER16_ARR_PERIOD 0xFFFF

typedef struct {
	uint64_t expected_time;
	volatile uint64_t isr_entry_time;
	volatile int irq_fired;
} irq_latency_params_t;

void irq_latency_config(void);
void irq_latency_test(void);

/////////////////////////////

//#define JITTER_TEST_ENABLE
#define JITTER_ITERATIONS 1000
#define JITTER_PERIOD_MS 10

void jitter_test(void);

/////////////////////////////

//#define CRITICAL_TEST_ENABLE
#define CRITICAL_ITERATIONS 1000

void critical_test(void);

/////////////////////////////

//#define MEM_TEST_ENABLE
void mem_test(void);

#endif /* HAL_RTOS_H_ */
