#include "ONENET.h"
#include <stdio.h>
#include <string.h>
#include <stdarg.h>
#include "mqtt_client.h"
#include "esp_log.h"


//网关
#define ONENET_PRODUCT_ID   "625ZnEiDLr"
#define ONENET_DEVICE_NAME  "esp32_host"
#define ONENET_PASSWORD     "version=2018-10-31&res=products%2F625ZnEiDLr%2Fdevices%2Fesp32_host&et=2549517655&method=md5&sign=Zb9F38u3apUr73qDULweAA%3D%3D"

//从机
#define MAX_SUB_DEVICES 10 //从机数量，单次上传设备数为10


//属性上报主题：网关/设备向平台发送属性数据
#define TOPIC_PROPERTY_POST  "$sys/"ONENET_PRODUCT_ID"/"ONENET_DEVICE_NAME"/thing/property/post"
#define TOPIC_PROPERTY_REPLY "$sys/"ONENET_PRODUCT_ID"/"ONENET_DEVICE_NAME"/thing/property/post/reply"
#define TOPIC_PROPERTY_SET   "$sys/"ONENET_PRODUCT_ID"/"ONENET_DEVICE_NAME"/thing/property/set"

static const char *TAG = "ONENET";
static esp_mqtt_client_handle_t client = NULL;
static bool mqtt_connected = false;

//向指定主题发布数据
static int mqtt_publish_data(const char *topic, const char *data)
{
    if (!client || !mqtt_connected)
    {
        ESP_LOGW(TAG, "MQTT not ready, skip publish");
        return -1;
    }
    int msg_id = esp_mqtt_client_publish(client, topic, data, 0, 1, 0);
    ESP_LOGI(TAG, "Publish topic=%s msg_id=%d", topic, msg_id);
    return msg_id;
}

//组装多个属性的json数据并上报到平台
void mqtt_upload_properties(int count, ...)
{
    va_list args;
    va_start(args, count);//初始化可变参数
    char data[256];
    //初始化json开头
    int offset = snprintf(data, sizeof(data),
                          "{\"id\":\"123\",\"version\":\"1.0\",\"params\":{");
    for (int i = 0; i < count; i++)
    {
        const char *key = va_arg(args, const char *);//取出属性值，如“temp"
        float value = va_arg(args, double);//取出属性值
 
        //拼接属性到json：格式为"key":{"value":val}，最后一个属性不加逗号
        offset += snprintf(data + offset, sizeof(data) - offset,
                           "\"%s\":{\"value\":%.1f}%s",
                           key, value, (i < count - 1) ? "," : "");
    }
    //闭合json
    snprintf(data + offset, sizeof(data) - offset, "}}");
    va_end(args);
    mqtt_publish_data(TOPIC_PROPERTY_POST, data);
}

//定义属性回调函数类型：平台下发属性时调用
typedef void (*property_callback_t)(cJSON *value);
//属性处理表：映射“属性键”与对应的回调函数
typedef struct
{
    const char *key;
    property_callback_t callback;
} property_handler_t;

__attribute__((weak)) void on_temp_change(cJSON *value) { (void)value; }
__attribute__((weak)) void on_humi_change(cJSON *value) { (void)value; }
// 属性处理表：将属性键与回调函数绑定
static property_handler_t property_table[] =
{
    { "temp", on_temp_change },
    { "humi", on_humi_change },
};
// 计算属性处理表的长度（用于循环遍历）
static const int property_count = sizeof(property_table) / sizeof(property_table[0]);

// 解析平台下发的JSON数据，并调用对应的回调函数
static void mqtt_parse_downlink(const char *data, int len)
{
    char *json_str = strndup(data, len);
    if (!json_str) return;
    cJSON *root = cJSON_Parse(json_str);
    if (!root) { free(json_str); return; }
    cJSON *params = cJSON_GetObjectItem(root, "params");
    if (params)
    {
        for (cJSON *child = params->child; child; child = child->next)
        {
            ESP_LOGI(TAG, "下发属性=%.1f", child->string);
            for (int i = 0; i < property_count; i++)
            {
                if (strcmp(child->string, property_table[i].key) == 0)
                {
                    property_table[i].callback(child);
                }
            }
        }
    }
    cJSON_Delete(root);
    free(json_str);
}

//MQTT事件回调函数：处理连接、断开、接收数据等事件
static void mqtt_event_handler(void *handler_args, esp_event_base_t base, int32_t event_id, void *event_data)
{
    esp_mqtt_event_handle_t event = event_data;
    switch ((esp_mqtt_event_id_t)event_id) {
    case MQTT_EVENT_CONNECTED:
        ESP_LOGI(TAG, "MQTT connected");
        mqtt_connected = true;
        //连接成功后订阅“属性上报回复”和“属性设置”主题
        esp_mqtt_client_subscribe(client, TOPIC_PROPERTY_REPLY, 1);
        esp_mqtt_client_subscribe(client, TOPIC_PROPERTY_SET, 1);
        break;
    case MQTT_EVENT_DISCONNECTED:
        ESP_LOGW(TAG, "MQTT disconnected");
        mqtt_connected = false;
        break;
    case MQTT_EVENT_DATA:
        ESP_LOGI(TAG, "MQTT data: %.*s", event->data_len, event->data);
        mqtt_parse_downlink(event->data, event->data_len);
        break;
    default:
        break;
    }
}

//初始化并启动OneNet MQTT连接
void onenet_start(void)
{
    esp_mqtt_client_config_t mqtt_cfg =
    {
        .broker.address.uri = "mqtt://mqtts.heclouds.com:1883",
        .credentials = {
            .username = ONENET_PRODUCT_ID,
            .client_id = ONENET_DEVICE_NAME,
            .authentication.password = ONENET_PASSWORD,
        },
        .session.keepalive = 60,
        .network.disable_auto_reconnect = false,
    };
    client = esp_mqtt_client_init(&mqtt_cfg);
    esp_mqtt_client_register_event(client, ESP_EVENT_ANY_ID, mqtt_event_handler, NULL);
    esp_mqtt_client_start(client);
}

