#include <string.h>
#include "pico/stdlib.h"
#include "pico/cyw43_arch.h"
#include "include/wifi_conn.h"
#include "include/mqtt_comm.h"
#include "hardware/adc.h"
#include "lwip/dns.h"
#include "lwip/ip_addr.h"
#include "FreeRTOS.h"
#include "task.h"
#include "semphr.h"

//Colocar os dados do wifi, para ser realizada a conexão e logo a publicações das mensagens

#define WIFI_SSID "MEDEIROS SILVA"
#define WIFI_PASS "lage1890"

const char *ip_str = NULL;
const uint led_pin_green = 11;

int button_state = 1;

SemaphoreHandle_t xPrintfMutex;
SemaphoreHandle_t xADCMutex;

const char *topico_temp = "aluno12/bitdoglab/temp";
const char *topico_joy = "aluno12/bitdoglab/botão";

void vReadTempTask(void *pvParameters){
    
    for(;;) {

        if (xSemaphoreTake(xADCMutex, portMAX_DELAY)) {

            adc_set_temp_sensor_enabled(true);
            adc_select_input(4);
            uint16_t raw = adc_read();
            adc_set_temp_sensor_enabled(false);
            xSemaphoreGive(xADCMutex);

            float voltage = raw * 3.3f / 4095;
            int temperature =(int) 27.0f - (voltage - 0.706f) / 0.001721f;

             //protege o recurso da saida STDIN
            if (xSemaphoreTake(xPrintfMutex, portMAX_DELAY)) {
                printf("Temperatura: %d C\n", temperature);
                //Publica a mensagem no BROKER MQTT
                mqtt_publicar(topico_temp,&temperature, TIPO_INT,1);
                gpio_put(led_pin_green,1);
                vTaskDelay(pdMS_TO_TICKS(200));
                gpio_put(led_pin_green,0);
                xSemaphoreGive(xPrintfMutex);
            }
        }
        vTaskDelay(pdMS_TO_TICKS(30000));
    }
}

void vReadButtonTask(void *pvParameters){
    // Configura o pino 5 como entrada com pull-up
    gpio_init(5);
    gpio_set_dir(5, GPIO_IN);
    gpio_pull_up(5);

    int last_button_state = 1; // botão não pressionado inicialmente (pull-up)
    int current_button_state;

    for(;;) {

        // Lê o estado atual do botão
        current_button_state = gpio_get(5);

        // Verifica se houve mudança de estado
        if(current_button_state != last_button_state){

            // Atualiza o último estado conhecido
            last_button_state = current_button_state;

            // Protege o recurso de saída STDIN
            if (xSemaphoreTake(xPrintfMutex, portMAX_DELAY)) {
                
                if(current_button_state == 0){
                    printf("Botão pressionado\n");
                    mqtt_publicar(topico_joy, "Botao pressionado", TIPO_STRING, 1);
                    gpio_put(led_pin_green, 1);
                    vTaskDelay(pdMS_TO_TICKS(50));
                    gpio_put(led_pin_green, 0);
                } else {
                    printf("Botão liberado\n");
                    mqtt_publicar(topico_joy, "Botao liberado", TIPO_STRING, 1);
                    gpio_put(led_pin_green, 1);
                    vTaskDelay(pdMS_TO_TICKS(50));
                    gpio_put(led_pin_green, 0);
                }

                xSemaphoreGive(xPrintfMutex);
            }
        }

        vTaskDelay(pdMS_TO_TICKS(50)); // pequena pausa para debouncing
    }
}





void init(){
    
    stdio_init_all();
    adc_init();
    gpio_init(led_pin_green);
    gpio_set_dir(led_pin_green, GPIO_OUT);
}

int main() {

    init();
    sleep_ms(2000);
    connect_to_wifi(WIFI_SSID, WIFI_PASS);
    //dnv_res("lagoadanta.susdigital.com.br",&ip_str);


    // if (ip_str == NULL){
    //     printf("Falha ao armazenar IP");
    //     return 0;
    // }

    //mosquitto_sub -h lagoadanta.susdigital.com.br -p 1883 -t "teste/mqtt/#" -u teste -P 12345
    
    printf("ip do broker: %s armazenado\n",ip_str);
    sleep_ms(100);
    mqtt_setup_noauth("BitDogLab", "192.168.100.83" ,1812);


    xPrintfMutex = xSemaphoreCreateMutex();
    if (xPrintfMutex == NULL) {
        // Falha ao criar mutex
        while (true) { printf("Erro ao criar mutex!\n"); sleep_ms(1000); }
    }

    xADCMutex = xSemaphoreCreateMutex();
    if (xADCMutex == NULL) {
        // Falha ao criar mutex
        while (true) { printf("Erro ao criar mutex!\n"); sleep_ms(1000); }
    }

    xTaskCreate(vReadTempTask, "ReadTemp Task", 512, NULL, 1, NULL);
    xTaskCreate(vReadButtonTask, "ReadJoy Task", 512, NULL, 1, NULL);


    vTaskStartScheduler();

    return 0;
}