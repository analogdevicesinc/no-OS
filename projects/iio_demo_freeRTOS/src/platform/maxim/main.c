/***************************************************************************//**
 *   @file   main.c
 *   @brief  Main function on maxim platform used by iio_demo_freeRTOS project.
 *   @author Robert Budai (robert.budai@analog.com)
********************************************************************************
 * Copyright (c) 2023-2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
*******************************************************************************/

#include "common_data.h"

extern int example_main();

/**
 * @brief IIOD example task
 * @param arg - Unused FreeRTOS task parameter.
 *
 * FreeRTOS task functions must match TaskFunction_t (void (*)(void *)) and
 * never return; delete the task if example_main() ever returns.
*/
void iiodTask(void *arg)
{
	(void)arg;
	example_main();
	vTaskDelete(NULL);
}

/**
 * @brief LED blinking task for multithreading example
 * @param arg - Unused FreeRTOS task parameter.
*/
void blinkingTask(void *arg)
{
	(void)arg;
	int ret = 0;
	struct no_os_gpio_desc *led_pin;
	ret = no_os_gpio_get(&led_pin, &gpio_ip);
	if (ret)
		vTaskDelete(NULL);

	ret = no_os_gpio_direction_output(led_pin, NO_OS_GPIO_LOW);
	if (ret)
		goto error_pin;

	bool led_on = true;
	while (1) {
		if (!led_on) {
			ret = no_os_gpio_set_value(led_pin, NO_OS_GPIO_HIGH);
			if (ret)
				goto error_pin;
			led_on = true;
			no_os_mdelay(100);
		}
		if (led_on) {
			ret = no_os_gpio_set_value(led_pin, NO_OS_GPIO_LOW);
			if (ret)
				goto error_pin;
			led_on = false;
			no_os_mdelay(100);
		}
	}

error_pin:
	no_os_gpio_remove(led_pin);
	vTaskDelete(NULL);
}

/**
 * @brief Creating iio example with blinking led task
 * @return  Returns error code
 *
*/
int create_tasks(void)
{
	int ret;
	TaskHandle_t iio_app_handle = NULL;
	TaskHandle_t led_task_handle = NULL;

	ret = xTaskCreate(iiodTask, (const char *)"iiodTask", configIIO_APP_STACK_SIZE,
			  NULL, tskIDLE_PRIORITY + 1, &iio_app_handle);
	if (ret != pdPASS) {
		printf("xTaskCreate() failed to create iiodTask task.\n");
		goto error_iio_demo_task;
	}
	ret = xTaskCreate(blinkingTask, (const char *)"blinkingTask",
			  configMINIMAL_STACK_SIZE, NULL, tskIDLE_PRIORITY + 1, &led_task_handle);
	if (ret != pdPASS) {
		printf("xTaskCreate() failed to create blinkingTask task.\n");
		goto error_blinking_task;
	}

	vTaskStartScheduler();

error_blinking_task:
	if (led_task_handle != NULL)
		vTaskDelete(led_task_handle);
error_iio_demo_task:
	if (iio_app_handle != NULL)
		vTaskDelete(iio_app_handle);

	return -1;
}

/**
 * @brief Main function of iio_demo_freeRTOS project
 * @return int - Returns error code
 */
int main()
{
#if TARGET_NUM == 32660
#error TARGET MAX32660 not supported
#endif

	return create_tasks();
}
