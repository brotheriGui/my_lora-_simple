#include "app_lora.h"
#include"string.h"
#include"slavelist.h"



// 队列句柄声明
QueueHandle_t lora_recv_queue;
QueueHandle_t lora_send_queue;



extern host_t* host_msg;  


static void app_lora_rx_task(void *arg)
{
    uint8_t c = 0;
	uint8_t c_pre = 0;
	uint8_t isRec = pdFALSE;
	uint8_t *recv = NULL;
	uint8_t i = 0;

    
    while (1) {
        uart_read_bytes(UART_NUM_2, &c, 1, portMAX_DELAY);
        //出现帧头 分两种 正在接收状态 非接收状态
        //出现帧尾 分两种 正在就收
        /* 没接收的时候出现了帧头 正确识别 开始接收 */
        if(c == LR_FRAME_HEAD_L && c_pre == LR_FRAME_HEAD_H && !isRec)
		{
			//判断为帧头
			isRec = pdTRUE;
			i = 0;
			recv = (uint8_t*)malloc(40 * sizeof(uint8_t)); //单位为字节
		}
        /* 接收的时候出现帧尾 正确数据 */
        else if(c == LR_FRAME_END_L && c_pre == LR_FRAME_END_H && isRec)
		{
			//判断为帧尾
			isRec = pdFALSE;
			recv[i-1] = '\0';
            //接收数据
            printf("接收从机回复：\n");
            for(uint8_t j=0;j<i;j++){printf("0x%02x ",recv[j]);}
            printf("\n");

			i = 0;
			//将数据部分即recv传给消息队列
            xQueueSend(lora_recv_queue,(void *)&recv,portMAX_DELAY);
            recv = NULL;
            //printf("free_heap_size = %ld\n", esp_get_free_heap_size());
		}
       
        //将数据存入数组中
		else if(isRec && i < 32)
		{
            recv[i++] = c;
			
		}else
		{
            if(isRec)free(recv);//i>=32,超过数组容量
            recv = NULL;
			isRec = pdFALSE;
			i=0;
		}	
		/* 记录上一个c */
		c_pre = c;
    }

}

void lora_ask_cmd_parse(uint8_t *recv)
{
    uint32_t slave_loraid = recv[3];
    slave_loraid = slave_loraid << 8;
    slave_loraid |= HOST_NETID;
    slave_loraid = slave_loraid << 8;
    slave_loraid |= recv[1];
    slave_loraid = slave_loraid << 8;
    slave_loraid |= recv[2]; 

    slave_l* slavel;
    uint8_t *data = &recv[4]; //数据位开始
    uint8_t i;
        
    slavel = slavelist_findby_loraid(host_msg->slave_list_head,slave_loraid);   

    /* 如果没有就构造 */
    if(slavel == NULL)
    {
        printf("--------\n");
        /* 新建链表 */
        slave_t s;
        s.lora_id = slave_loraid;
        printf("new slave :%lx\n",s.lora_id);

        for(i=0;i<DATA_NUM;i++)
        {
            s.data_value[i] = 0;
        }
        slavelist_add(host_msg->slave_list_head, s);
        slavel = slavelist_findby_loraid(host_msg->slave_list_head,slave_loraid);
        if(slavel == NULL)return;
        printf("--------\n");
        //return ;
    }

    for(i=0;i<DATA_NUM;i++)
    {
        slavel->data.data_value[i] = data[2*i];
        slavel->data.data_value[i] = slavel->data.data_value[i]<<8;
        slavel->data.data_value[i] |= data[2*i+1];
    }

    //温湿度数据转换

    //打印温湿度数据：
    // 提取湿度：高8位=整数，低8位=小数
    uint8_t hum_int = (slavel->data.data_value[1]>>8) & 0xFF;
    uint8_t hum_dec = slavel->data.data_value[1] & 0xFF;

    // 提取温度：高8位=整数，低8位=小数
    uint8_t temp_int = (slavel->data.data_value[0]>>8) & 0xFF;
    uint8_t temp_dec = slavel->data.data_value[0] & 0xFF;

    // 打印格式：湿度: 50.7%RH, 温度: 27.8°C
    printf("-----------------------------------\n");
    printf("lora id: %lx\n",slavel->data.lora_id);
    printf("湿度: %d.%d%%RH, 温度: %d.%d°C\r\n", hum_int, hum_dec, temp_int, temp_dec);
    printf("\n");
    printf("-----------------------------------\n");

    return ;   
}



/* lora接收任务 */
static void app_lora_recv_data_parse_task(void *arg)
{
    uint8_t * lora_recv;
    //uint8_t i;
    while(1)
    {
        if(xQueueReceive( lora_recv_queue, (void *)&lora_recv, portMAX_DELAY ) == pdPASS)
        {
            if(*lora_recv == LR_FRAME_ACK)
                {lora_ask_cmd_parse(lora_recv);}
            free(lora_recv);
        }  
    }

}

/* lora发送任务 */
static void app_lora_send_data_parse_task(void *arg)
{
    uint8_t * lora_send;
    uint8_t len = 0;
    while(1)
    {
        if(xQueueReceive( lora_send_queue, (void *)&lora_send, portMAX_DELAY ) == pdPASS)
        {
            if(lora_send != NULL)
            {
                vTaskDelay(200 / portTICK_PERIOD_MS);
                len = *lora_send;//数据传过来时lora_send指向的是数据大小的位置
			    lora_send = lora_send - len;//将指针指到需要发送的起始位置
			    lora_send_data(lora_send,len);
            
                //定时发送数据
                // printf("网关发送数据：\n");
                // for (int i = 0; i < len; i++){printf("0x%02x ", lora_send[i]);}
                // printf("\n");
                // printf("等待从机回复\n");
			    
                free(lora_send);
            }

        }
    }

}

//查询所有从机传感器数据
// void app_lora_send_query_data_task(void *arg)
// {
//     uint8_t* lora_send;
//     uint8_t* lora_send_start;
//     while(1)
//     {
//         lora_send = (uint8_t*)malloc(100 * sizeof(uint8_t));
//         lora_send_start = lora_send;
//         if (lora_send)
//         {
//             //网关广播，信道0d都可接收
//             arr_add_data(lora_send,0xff);
//             arr_add_data(lora_send,0xff);
//             arr_add_data(lora_send,0x0d);            
//             arr_add_data(lora_send,LR_FRAME_HEAD_H);
//             arr_add_data(lora_send,LR_FRAME_HEAD_L);
//             arr_add_data(lora_send,LR_FRAME_QUERY);    
//             arr_add_data(lora_send,LR_FRAME_END_H);
//             arr_add_data(lora_send,LR_FRAME_END_L);
//             arr_add_data(lora_send,lora_send-lora_send_start);
//             lora_send --;            
//             xQueueSend(lora_send_queue,(void *)&lora_send,portMAX_DELAY);
//         }
//         //printf("free_heap_size = %ld\n", esp_get_free_heap_size());
//         vTaskDelay(5000 / portTICK_PERIOD_MS);
//     }
// }


void app_lora_init(void)
{
    lora_init();
    
    lora_recv_queue = xQueueCreate(10, sizeof(uint8_t *));
    lora_send_queue = xQueueCreate(10, sizeof(uint8_t *));

    xTaskCreate(app_lora_rx_task, "lora_rx_task", 1024*2, NULL, 15, NULL);

    xTaskCreate(app_lora_recv_data_parse_task, "app_lora_recv_data_parse_task", 1024*2, NULL, 15, NULL);
    
    xTaskCreate(app_lora_send_data_parse_task, "app_lora_send_data_parse_task", 1024*2, NULL, 15, NULL);

    //xTaskCreate(app_lora_send_query_data_task, "app_lora_send_query_data_task", 1024*2, NULL, 15, NULL);

}
