#ifndef __ONENET_H__
#define __ONENET_H__

#include "cJSON.h"

void onenet_start(void);
//属性上传示例：mqtt_upload_properties(2, "temp", 25.8f, "humi", 68.3f);
void mqtt_upload_properties(int count, ...);
void on_temp_change(cJSON *value);
void on_humi_change(cJSON *value);
void on_key_change(cJSON *value);


#endif