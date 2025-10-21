#include <stdio.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <driver/gpio.h>
#include <esp_log.h>

#define RELE GPIO_NUM_4

extern "C" void app_main(void)
{
	gpio_set_direction(RELE, GPIO_MODE_OUTPUT);

	while(true){
		gpio_set_level(RELE, 1);
		vTaskDelay(pdMS_TO_TICKS(500));

		gpio_set_level(RELE, 0);
		vTaskDelay(pdMS_TO_TICKS(500));
	}

}
