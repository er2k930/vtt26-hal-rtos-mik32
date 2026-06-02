#include <csr.h>
#include <mik32_hal_irq.h>
#include <mik32_hal_timer16.h>
#include <xprintf.h>
#include <FreeRTOS.h>
#include <task.h>
#include "hal_rtos.h"

#ifdef CTX_SWITCH_TEST_ENABLE

ctx_switch_params_t ctx_params;

static void ctx_switch_task_passive(void *p) {
	for (;;) {
		ctx_params.time_at_entry = rdcycle();
		ctx_params.measurement_ready = 1;
		taskYIELD();
	}
}

uint32_t diffs[CTX_SWITCH_ITERATIONS];
static void ctx_switch_task_active(void *p) {
	int count = 0;

	while (count < CTX_SWITCH_ITERATIONS) {
		ctx_params.measurement_ready = 0;
		ctx_params.time_before_yield = rdcycle();
		taskYIELD();

		while (!ctx_params.measurement_ready) {}

		diffs[count] = ctx_params.time_at_entry - ctx_params.time_before_yield;
		count++;
	}

	uint64_t min = UINT64_MAX;
	uint64_t max = 0;
	uint64_t sum = 0;

	for (int i = 0; i < CTX_SWITCH_ITERATIONS; ++i) {
		if (diffs[i] < min)
			min = diffs[i];
		if (diffs[i] > max)
			max = diffs[i];
		sum += diffs[i];
	}
	uint64_t avg = sum / CTX_SWITCH_ITERATIONS;

	xprintf("Min: %lu\n", (uint32_t) min);
	xprintf("Max: %lu\n", (uint32_t) max);
	xprintf("Avg: %lu\n", (uint32_t) avg);

	vTaskDelete(NULL);
}

void ctx_switch_test(void) {
	xTaskCreate(ctx_switch_task_passive, "task1", 256, NULL, configMAX_PRIORITIES - 1, NULL);
	xTaskCreate(ctx_switch_task_active,  "task2", 2048, NULL, configMAX_PRIORITIES - 1, NULL);
	vTaskStartScheduler();
}

#else

void ctx_switch_test(void) {}

#endif /* CTX_SWITCH_TEST_ENABLE */

/////////////////////////////

#ifdef IRQ_LATENCY_TEST_ENABLE

Timer16_HandleTypeDef htimer16_1;
irq_latency_params_t irq_params;

void irq_latency_config(void) {
	htimer16_1.Instance = TIMER16_1;
	htimer16_1.Clock.Source = TIMER16_SOURCE_INTERNAL_SYSTEM;
	htimer16_1.CountMode = TIMER16_COUNTMODE_INTERNAL;
	htimer16_1.Clock.Prescaler = TIMER16_PRESCALER_1;
	htimer16_1.ActiveEdge = TIMER16_ACTIVEEDGE_RISING;
	htimer16_1.Preload = TIMER16_PRELOAD_AFTERWRITE;
	htimer16_1.Trigger.Source = TIMER16_TRIGGER_TIM1_GPIO1_9;
	htimer16_1.Trigger.ActiveEdge = TIMER16_TRIGGER_ACTIVEEDGE_SOFTWARE;
	htimer16_1.Trigger.TimeOut = TIMER16_TIMEOUT_DISABLE;
	htimer16_1.Filter.ExternalClock = TIMER16_FILTER_NONE;
	htimer16_1.Filter.Trigger = TIMER16_FILTER_NONE;
	htimer16_1.EncoderMode = TIMER16_ENCODER_DISABLE;
	htimer16_1.Waveform.Enable = TIMER16_WAVEFORM_GENERATION_ENABLE;
	htimer16_1.Waveform.Polarity = TIMER16_WAVEFORM_POLARITY_NONINVERTED;
	HAL_Timer16_Init(&htimer16_1);
	HAL_EPIC_MaskLevelSet(HAL_EPIC_TIMER16_1_MASK);
	HAL_IRQ_EnableInterrupts();
	HAL_Timer16_StartPWM_IT(&htimer16_1, IRQ_LATENCY_TIMER16_ARR_PERIOD, IRQ_LATENCY_TIMER16_ARR_PERIOD / 2);
}

uint32_t lats[IRQ_LATENCY_ITERATIONS];
static void irq_task(void *p) {
	int count = 0;

	irq_latency_config();
	uint16_t current = HAL_Timer16_GetCounterValue(&htimer16_1);
	uint64_t now = rdcycle();
	irq_params.expected_time = now + (IRQ_LATENCY_TIMER16_ARR_PERIOD + 1 - current);

	while (count < IRQ_LATENCY_ITERATIONS) {
		irq_params.irq_fired = 0;

		while (!irq_params.irq_fired) {}

		lats[count] = irq_params.isr_entry_time - irq_params.expected_time;
		irq_params.expected_time += IRQ_LATENCY_TIMER16_ARR_PERIOD + 1;

		count++;
	}

	uint64_t min = UINT64_MAX;
	uint64_t max = 0;
	uint64_t sum = 0;

	for (int i = 0; i < IRQ_LATENCY_ITERATIONS; ++i) {
		if (lats[i] < min)
			min = lats[i];
		if (lats[i] > max)
			max = lats[i];
		sum += lats[i];
	}
	uint64_t avg = sum / IRQ_LATENCY_ITERATIONS;

	xprintf("Min: %lu\n", (uint32_t) min);
	xprintf("Max: %lu\n", (uint32_t) max);
	xprintf("Avg: %lu\n", (uint32_t) avg);

	vTaskDelete(NULL);
}

void irq_latency_test(void) {
	xTaskCreate(irq_task, "irq", 2048, NULL, configMAX_PRIORITIES - 1, NULL);
	vTaskStartScheduler();
}

#else

void irq_latency_test(void) {}
void irq_latency_config(void) {}

#endif /* IRQ_LATENCY_TEST_ENABLE */

/////////////////////////////

#ifdef JITTER_TEST_ENABLE

#define CYCLES_PER_TICK (configCPU_CLOCK_HZ / configTICK_RATE_HZ)
#define PERIOD_TICKS pdMS_TO_TICKS(JITTER_PERIOD_MS)
#define EXPECTED_PERIOD PERIOD_TICKS * CYCLES_PER_TICK

uint32_t jit[JITTER_ITERATIONS];
static void periodic_task(void *p) {
	TickType_t last_wake = xTaskGetTickCount();
	uint64_t prev_time = rdcycle();

    for (int i = 0; i < JITTER_ITERATIONS; ++i) {
        vTaskDelayUntil(&last_wake, PERIOD_TICKS);
        uint64_t now = rdcycle();
        uint64_t actual_period = now - prev_time;
        int32_t jitter = actual_period - EXPECTED_PERIOD;
        if (jitter < 0) jitter = -jitter;
        jit[i] = (uint32_t)jitter;
        prev_time = now;
    }

	uint64_t min = UINT64_MAX;
	uint64_t max = 0;
	uint64_t sum = 0;

	for (int i = 0; i < JITTER_ITERATIONS; ++i) {
		if (jit[i] < min)
			min = jit[i];
		if (jit[i] > max)
			max = jit[i];
		sum += jit[i];
	}
	uint64_t avg = sum / JITTER_ITERATIONS;

	xprintf("Min: %lu\n", (uint32_t) min);
	xprintf("Max: %lu\n", (uint32_t) max);
	xprintf("Avg: %lu\n", (uint32_t) avg);

	vTaskDelete(NULL);
}

void jitter_test(void) {
	xTaskCreate(periodic_task, "jitter", 2048, NULL, configMAX_PRIORITIES - 1, NULL);
	vTaskStartScheduler();
}

#else

void jitter_test(void) {}

#endif /* JITTER_TEST_ENABLE */

/////////////////////////////

#ifdef CRITICAL_TEST_ENABLE

uint32_t crit[CRITICAL_ITERATIONS];
static void critical_task(void *p) {
	int count = 0;

    while (count < CRITICAL_ITERATIONS) {
        uint64_t t_start = rdcycle();
        taskENTER_CRITICAL();
        taskEXIT_CRITICAL();
        uint64_t t_end = rdcycle();
        uint32_t duration = t_end - t_start;
        crit[count] = duration;
        count++;
    }

	uint64_t min = UINT64_MAX;
	uint64_t max = 0;
	uint64_t sum = 0;

	for (int i = 0; i < CRITICAL_ITERATIONS; ++i) {
		if (crit[i] < min)
			min = crit[i];
		if (crit[i] > max)
			max = crit[i];
		sum += crit[i];
	}
	uint64_t avg = sum / CRITICAL_ITERATIONS;

	xprintf("Min: %lu\n", (uint32_t) min);
	xprintf("Max: %lu\n", (uint32_t) max);
	xprintf("Avg: %lu\n", (uint32_t) avg);

	vTaskDelete(NULL);
}

void critical_test(void) {
	xTaskCreate(critical_task, "crit", 2048, NULL, configMAX_PRIORITIES - 1, NULL);
	vTaskStartScheduler();
}

#else

void critical_test(void) {}

#endif /* CRITICAL_TEST_ENABLE */

/////////////////////////////

#ifdef MEM_TEST_ENABLE

static void mem_task(void *p) {
	volatile int i = 0;
	for (;;) i++;
}

void mem_test(void) {
	xTaskCreate(mem_task, "mem", 128, NULL, configMAX_PRIORITIES - 1, NULL);
	vTaskStartScheduler();
}

#else

void mem_test(void) {}

#endif /* MEM_TEST_ENABLE */

extern void freertos_risc_v_trap_handler();
__attribute__((section(".ram_text"))) void raw_trap_handler() {
	freertos_risc_v_trap_handler();
}

__attribute__((section(".ram_text"))) void freertos_risc_v_application_interrupt_handler(void) {
#ifdef IRQ_LATENCY_TEST_ENABLE
	if (EPIC_CHECK_TIMER16_1()) {
		if (__HAL_TIMER16_GET_FLAG_IT(&htimer16_1, TIMER16_FLAG_ARROK)) {
			__HAL_TIMER16_CLEAR_FLAG(&htimer16_1, TIMER16_FLAG_ARROK);
		}
		if (__HAL_TIMER16_GET_FLAG_IT(&htimer16_1, TIMER16_FLAG_CMPOK)) {
			__HAL_TIMER16_CLEAR_FLAG(&htimer16_1, TIMER16_FLAG_CMPOK);
		}
		if (__HAL_TIMER16_GET_FLAG_IT(&htimer16_1, TIMER16_FLAG_ARRM)) {
			irq_params.isr_entry_time = rdcycle();
			irq_params.irq_fired = 1;
			__HAL_TIMER16_CLEAR_FLAG(&htimer16_1, TIMER16_FLAG_ARRM);
		}
		if (__HAL_TIMER16_GET_FLAG_IT(&htimer16_1, TIMER16_FLAG_CMPM)) {
			__HAL_TIMER16_CLEAR_FLAG(&htimer16_1, TIMER16_FLAG_CMPM);
		}
	}
#endif /* IRQ_LATENCY_TEST_ENABLE */
	HAL_EPIC_Clear(0xFFFFFFFF);
}
