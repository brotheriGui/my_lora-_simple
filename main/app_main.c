/* UART asynchronous example, that uses separate RX and TX tasks

   This example code is in the Public Domain (or CC0 licensed, at your option.)

   Unless required by applicable law or agreed to in writing, this
   software is distributed on an "AS IS" BASIS, WITHOUT WARRANTIES OR
   CONDITIONS OF ANY KIND, either express or implied.
*/

#include "app_lora.h"
#include "wifi.h"
#include"stdio.h"
#include "esp_log.h"
#include "onenet.h"

host_t* host_msg;
slave_l* slave_list_head;


// void on_temp_change(cJSON *value)
// {
//     if (cJSON_IsNumber(value))
//     {
//         ESP_LOGI(TAG, "[下发回调] 温度: %d", value->valueint);//取整数
//     }
// }
// void on_humi_change(cJSON *value)
// {
//     if (cJSON_IsNumber(value))
//     {
//         ESP_LOGI(TAG, "[下发回调] 湿度: %d", value->valueint);
//     }
// }




void app_main(void)
{   

    host_msg = (host_t*)malloc(sizeof(host_t));
    host_msg->slave_list_head = slavelist_init();
    
    // app_wifi_init();
    // vTaskDelay(50);
    
    // onenet_start();
    // vTaskDelay(50);

    app_lora_init();
    //vTaskDelay(500);    
    while(1)
    {
        vTaskDelay(3000);
    }

      
}
