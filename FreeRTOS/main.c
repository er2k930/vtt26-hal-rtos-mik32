#include <mik32_hal.h>
#include <mik32_hal_pcc.h>
#include <mik32_hal_gpio.h>
#include <mik32_hal_irq.h>
#include <mik32_hal_spifi_w25.h>

#include <xprintf.h>
#include <uart_lib.h>

#include "hal_rtos.h"

void SystemClock_Config(void);
void GPIO_Init(void);
void SPIFI_Init(void);

int main() {
	SystemClock_Config();
	GPIO_Init();
	SPIFI_Init();
	UART_Init(UART_0, 3333, UART_CONTROL1_TE_M, 0, 0);
	xprintf("Start\n");

	//ctx_switch_test();

	//irq_latency_test();

	//jitter_test();

	//critical_test();

	//mem_test();

	for (;;) {}
}

void SystemClock_Config(void) {
	PCC_InitTypeDef PCC_OscInit = { 0 };
	PCC_OscInit.OscillatorEnable = PCC_OSCILLATORTYPE_ALL;
	PCC_OscInit.FreqMon.OscillatorSystem = PCC_OSCILLATORTYPE_OSC32M;
	PCC_OscInit.FreqMon.ForceOscSys = PCC_FORCE_OSC_SYS_UNFIXED;
	PCC_OscInit.FreqMon.Force32KClk = PCC_FREQ_MONITOR_SOURCE_OSC32K;
	PCC_OscInit.AHBDivider = 0;
	PCC_OscInit.APBMDivider = 0;
	PCC_OscInit.APBPDivider = 0;
	PCC_OscInit.HSI32MCalibrationValue = 128;
	PCC_OscInit.LSI32KCalibrationValue = 8;
	PCC_OscInit.RTCClockSelection = PCC_RTC_CLOCK_SOURCE_AUTO;
	PCC_OscInit.RTCClockCPUSelection = PCC_CPU_RTC_CLOCK_SOURCE_OSC32K;
	HAL_PCC_Config(&PCC_OscInit);
	__HAL_PCC_GPIO_0_CLK_ENABLE();
	__HAL_PCC_GPIO_1_CLK_ENABLE();
	__HAL_PCC_UART_0_CLK_ENABLE();
	__HAL_PCC_TIMER16_1_CLK_ENABLE();
	__HAL_PCC_GPIO_IRQ_CLK_ENABLE();
	__HAL_PCC_EPIC_CLK_ENABLE();
}

void GPIO_Init(void) {
	GPIO_InitTypeDef GPIO_InitStruct = { 0 };
	GPIO_InitStruct.Pin = GPIO_PIN_3;
	GPIO_InitStruct.Mode = HAL_GPIO_MODE_GPIO_OUTPUT;
	GPIO_InitStruct.Pull = HAL_GPIO_PULL_NONE;
	HAL_GPIO_Init(GPIO_0, &GPIO_InitStruct);
	HAL_GPIO_Init(GPIO_1, &GPIO_InitStruct);
}

void SPIFI_Init(void) {
	SPIFI_HandleTypeDef spifi = {
		.Instance = SPIFI_CONFIG,
		.cacheEnabled = SPIFI_CACHE_ENABLE,
		.dataCacheEnabled = SPIFI_DATA_CACHE_DISABLE
	};
	HAL_SPIFI_W25_InitQuadModeFromFlash(&spifi);
}
