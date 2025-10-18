#include "wifi.h"


static const char *TAG1 = "APP_WIFI";

void wifi_event_handler(void* arg, esp_event_base_t event_base, int32_t event_id, void* event_data) 
{
    //处理WiFi启动事件：启动后立即连接AP
    if (event_base == WIFI_EVENT)
    {
        switch (event_id)
        {
        case WIFI_EVENT_STA_START:/* constant-expression */
            /* code */
            esp_wifi_connect();
            //printf("WIFI CONNECT\n");
            break;
        case WIFI_EVENT_STA_CONNECTED:
            ESP_LOGI("TEST_ESP32","WIFI CONNECT");
            break;
        case WIFI_EVENT_STA_DISCONNECTED:
            ESP_LOGI(TAG1, "与 AP 断开连接，尝试重连...");
            esp_wifi_connect(); // 重新连接
            break;

        default:
            break;
        }
    }
    if(event_base == IP_EVENT && event_id == IP_EVENT_STA_GOT_IP) {
        ip_event_got_ip_t* event = (ip_event_got_ip_t*) event_data;
        ESP_LOGI(TAG1, "连接成功！获取 IP: " IPSTR, IP2STR(&event->ip_info.ip));
    }
}


void app_wifi_init(void)
{
    esp_err_t err = nvs_flash_init();
    if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        err = nvs_flash_init();
    }
    ESP_ERROR_CHECK(err);
    nvs_flash_init();
    ESP_LOGI(TAG1, "NVS 初始化完成");

    esp_netif_init();
    ESP_LOGI(TAG1, "网络接口初始化完成");

    esp_event_loop_create_default();
    esp_netif_create_default_wifi_sta();
    ESP_LOGI(TAG1, "事件循环和 STA 接口初始化完成");

    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    esp_wifi_init(&cfg);
    ESP_LOGI(TAG1, "WiFi 驱动初始化完成");

    esp_event_handler_instance_register(WIFI_EVENT, ESP_EVENT_ANY_ID, wifi_event_handler, NULL, NULL);
    esp_event_handler_instance_register(IP_EVENT, IP_EVENT_STA_GOT_IP, wifi_event_handler, NULL, NULL);
    ESP_LOGI(TAG1, "事件处理函数注册完成");

    
    //wifi账号密码配置
    wifi_config_t cfg_sta = {
        .sta = {
            .ssid = "KB133_NEW",
            .password = "RFID2021",
               }
    };
    
    esp_wifi_set_mode(WIFI_MODE_STA);//设置为STA模式
    esp_wifi_set_config(WIFI_IF_STA, (wifi_config_t *) &cfg_sta);//应用配置
    ESP_LOGI(TAG1, "WiFi 配置完成(SSID: %s)", cfg_sta.sta.ssid);
    

    esp_wifi_set_storage(WIFI_STORAGE_RAM);

    esp_wifi_start();
    ESP_LOGI(TAG1, "WiFi 启动完成，等待事件触发连接");

}