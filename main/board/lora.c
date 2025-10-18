#include "lora.h"
#include "app_lora.h"





void lora_mode_config(enum lora_mode mode)
{
    switch (mode)
    {
    case lora_mode_trans:
        LORA_M0(0);LORA_M1(0);break;
    case lora_mode_wor:
        LORA_M0(1);LORA_M1(0);break;
    case lora_mode_cofg:
        LORA_M0(0);LORA_M1(1);break;
    case lora_mode_sleep:
        LORA_M0(1);LORA_M1(1);break;
        
    }
    vTaskDelay(200 / portTICK_PERIOD_MS);
    // if (READ_AUX == 1)
    //     return 0;

}


// Setup UART buffered IO with event queue
const int uart_buffer_size = (1024 * 2);
QueueHandle_t uart_queue;

//uint8_t test_send[13] = {0xff,0xff,0x0d,0xff,0xfe,0xaa,0xa5,0xaf,0x00,0x00,0xff,0xfd,'\0'};


void lora_gpio_init()
{
    gpio_config_t io_conf;  // 定义一个gpio_config类型的结构体，下面的都算对其进行的配置

    io_conf.intr_type = GPIO_INTR_DISABLE;  // 禁止中断  
    io_conf.mode = GPIO_MODE_OUTPUT;            // 选择输出模式
    io_conf.pin_bit_mask = LORA_GPIO_OUTPUT_PIN_SEL; // 配置GPIO_OUT寄存器
    io_conf.pull_down_en = 0;                   // 禁止下拉
    io_conf.pull_up_en = 0;                     // 禁止上拉
    gpio_config(&io_conf);   

    io_conf.intr_type = GPIO_INTR_DISABLE;
    io_conf.mode = GPIO_MODE_INPUT;
    io_conf.pin_bit_mask = LORA_GPIO_INPUT_PIN_SEL;
    io_conf.pull_down_en = GPIO_PULLDOWN_ENABLE;
    io_conf.pull_up_en = GPIO_PULLUP_DISABLE;
    gpio_config(&io_conf);

    LORA_M0(0);
    LORA_M1(0);
}



void lora_uart_init(void) {
     uart_config_t uart_config = {
        .baud_rate = 9600,
        .data_bits = UART_DATA_8_BITS,
        .parity = UART_PARITY_DISABLE,
        .stop_bits = UART_STOP_BITS_1,
        .flow_ctrl = UART_HW_FLOWCTRL_DISABLE,
        .source_clk = UART_SCLK_DEFAULT,
    };
    // We won't use a buffer for sending data.
    //uart_driver_install(UART_NUM_2, RX_BUF_SIZE * 2, 0, 0, NULL, 0);

    // Install UART driver using an event queue here
    ESP_ERROR_CHECK(uart_driver_install(UART_NUM_2, uart_buffer_size,0, 0, NULL, 0));
    uart_param_config(UART_NUM_2, &uart_config);
    uart_set_pin(UART_NUM_2, TXD_PIN, RXD_PIN, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE);
}


uint32_t lora_send_data(uint8_t* data,uint32_t len)
{
    //const int len = strlen((unsigned int *)data);
     int txBytes = uart_write_bytes(UART_NUM_2, data, len);
    //ESP_LOGI(logName, "Wrote %d bytes", txBytes);
    return txBytes;
}

void lora_reg_config(lora_reg reg)
{
    uint8_t i = 0;
    uint8_t send[10];
    send[0] = 0xc0;
    send[1] = 0x00;
    send[2] = 0x07;
    for(i = 0; i < 7; i++)
    {
        send[3+i] = reg.word[i];
    }

    lora_send_data(send,10);
}


//lora主机配置
void lora_host_config()
{
    lora_reg reg;
    lora_mode_config(lora_mode_cofg);
    reg.value.ADDH = HOST_ADDH;
    reg.value.ADDL = HOST_ADDL;
    reg.value.NETID = HOST_NETID;
    reg.value.REG0 = 0xe2;  //0x62 波特率9600；0xe2  波特率115200；配置模式时模块应为0x62状态下
    reg.value.REG1 = 0;
    reg.value.REG2 = HOST_CH;//0x0d，网络地址，相互通信时网络地址需相同
    reg.value.REG3 = 0x40;  //定点传输

    //C0 00 07 00 01 02 62 00 0d 40 
    lora_reg_config(reg);
    vTaskDelay(100 / portTICK_PERIOD_MS);
    
    uart_set_baudrate(UART_NUM_2, 115200);
    
    lora_mode_config(lora_mode_trans);
	vTaskDelay(1000 / portTICK_PERIOD_MS);
}



void lora_init(void)
{
    lora_uart_init();
    lora_gpio_init();
    lora_host_config();
}
