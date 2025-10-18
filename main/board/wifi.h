#ifndef __WIFI_H__
#define __WIFI_H__


#include "app_lora.h"

#include "esp_wifi_types.h"
#include "esp_event.h"
#include "esp_wifi.h"
#include <esp_log.h>
#include <esp_netif.h>
#include <esp_netif_ip_addr.h>
#include <nvs_flash.h>
#include "mqtt_client.h"



void app_wifi_init(void);


#endif
