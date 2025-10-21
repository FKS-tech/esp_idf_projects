#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include <stdio.h>

extern "C" void app_main(void)
{
	gpio_set_direction(GPIO_NUM_2, GPIO_MODE_OUTPUT);

	while(true){
		gpio_set_level(GPIO_NUM_2, 1);
		printf("Led on \n");
		vTaskDelay(500 / portTICK_PERIOD_MS);

		gpio_set_level(GPIO_NUM_2, 0);
		printf("Led off \n");
		vTaskDelay(500 / portTICK_PERIOD_MS);
	}

}
