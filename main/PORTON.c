// Librerias
#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "esp_log.h"
#include "ultrasonic.h"


// Macros
#define ENT_CONTROL GPIO_NUM_15
#define ENT_CC GPIO_NUM_41
#define ENT_CA GPIO_NUM_42

#define SAL_ABRIR GPIO_NUM_48
#define SAL_CERRAR GPIO_NUM_45

#define EDO_ABIERTO 0
#define EDO_ABRIENDO 1
#define EDO_CERRADO 2
#define EDO_CERRANDO 3

#define TRIGGER_GPIO GPIO_NUM_5
#define ECHO_GPIO GPIO_NUM_18

#define MAX_DISTANCE_CM 600 // 5m max

// Variables Globales
uint8_t estado = EDO_CERRADO;

float distancia; 

ultrasonic_sensor_t sensor = {
    .trigger_pin = TRIGGER_GPIO,
    .echo_pin = ECHO_GPIO
};

const char* TAG = "PORTON";

// Prototipos de funciones
void configurar(uint8_t, uint8_t, uint8_t, uint8_t, uint8_t);

// Función principal del programa
void app_main(void)
{
    configurar(ENT_CONTROL, ENT_CC, ENT_CA, SAL_ABRIR, SAL_CERRAR);

    ESP_LOGI(TAG, "Estado: CERRADO");
    while (true)
    {
        switch (estado)
        {
        case EDO_CERRADO:
            gpio_set_level(SAL_ABRIR, 0);
            gpio_set_level(SAL_CERRAR, 0);
            if (gpio_get_level(ENT_CONTROL) == 0)
            {
                estado = EDO_ABRIENDO;
                ESP_LOGI(TAG, "Estado: ABRIENDO");
            }
            break;
        case EDO_ABRIENDO:
            gpio_set_level(SAL_ABRIR, 1);
            gpio_set_level(SAL_CERRAR, 0);
            if (gpio_get_level(ENT_CA) == 0)
            {
                ESP_LOGI(TAG, "Estado: ABIERTO");
                estado = EDO_ABIERTO;
            }
            break;
        case EDO_ABIERTO:
            gpio_set_level(SAL_ABRIR, 0);
            gpio_set_level(SAL_CERRAR, 0);
            for(uint8_t i = 10; i > 0; i--)
            {
                ESP_LOGW(TAG, "Tiempo para cerrar: %d ...", i);
                vTaskDelay(1000 / portTICK_PERIOD_MS); // Wait for 1 second before checking again    
            }
            estado = EDO_CERRANDO;
            ESP_LOGI(TAG, "Estado: CERRANDO");
        
            break;
        case EDO_CERRANDO:
            gpio_set_level(SAL_ABRIR, 0);
            gpio_set_level(SAL_CERRAR, 1);
            esp_err_t res = ultrasonic_measure(&sensor, MAX_DISTANCE_CM, &distancia);
            if (res == ESP_OK)
            {
                if(distancia < 1)
                {
                    ESP_LOGI(TAG, "Estado: ABRIENDO");
                    estado = EDO_ABRIENDO;
                }
                ESP_LOGE(TAG, "Distancia medida: %.2f m", distancia);    
            }
            if (gpio_get_level(ENT_CC) == 0)
            {
                ESP_LOGI(TAG, "Estado: CERRADO");
                estado = EDO_CERRADO;
            }
            break;
        }
        vTaskDelay(100 / portTICK_PERIOD_MS); // Delay to avoid busy-waiting
    }
}

void configurar(uint8_t entrada_Control, 
                uint8_t entrada_CC, 
                uint8_t entrada_CA, 
                uint8_t salida_ABRIR, 
                uint8_t salida_CERRAR)
{
    gpio_reset_pin(entrada_Control);
    gpio_set_direction(entrada_Control, GPIO_MODE_INPUT);

    gpio_reset_pin(entrada_CC);
    gpio_set_direction(entrada_CC, GPIO_MODE_INPUT);

    gpio_reset_pin(entrada_CA);
    gpio_set_direction(entrada_CA, GPIO_MODE_INPUT);

    gpio_reset_pin(salida_ABRIR);
    gpio_set_direction(salida_ABRIR, GPIO_MODE_OUTPUT);
    gpio_set_level(salida_ABRIR, 0); // Initialize to low

    gpio_reset_pin(salida_CERRAR);
    gpio_set_direction(salida_CERRAR, GPIO_MODE_OUTPUT);
    gpio_set_level(salida_CERRAR, 0); // Initialize to low

    ultrasonic_init(&sensor);
}
