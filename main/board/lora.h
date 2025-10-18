#ifndef __LORA_H__
#define __LORA_H__


#include "my_config.h"
#include "driver/gpio.h"


#define TXD_PIN (GPIO_NUM_17)
#define RXD_PIN (GPIO_NUM_16)

//测试用低电平引脚
//#define GPIO_PIN_LOW_1 (GPIO_NUM_4)


// LORA_M0
#define LORA_M0_PIN         GPIO_NUM_25
// LORA_M1
#define LORA_M1_PIN         GPIO_NUM_26
// LORA_AUX
#define LORA_AUX_PIN        GPIO_NUM_27

#define LORA_GPIO_OUTPUT_PIN_SEL  (1ULL<<LORA_M0_PIN)|(1ULL<<LORA_M1_PIN)  // 配置GPIO_OUT位寄存器
#define LORA_GPIO_INPUT_PIN_SEL   (1ULL<<LORA_AUX_PIN)
#define LORA_M0(a)          gpio_set_level(LORA_M0_PIN,a)
#define LORA_M1(a)          gpio_set_level(LORA_M1_PIN,a)
#define READ_AUX            gpio_get_level(LORA_AUX_PIN)



/* 通过改变M0 M1的引脚即可配置lora */
enum lora_mode
{
	lora_mode_trans,
	lora_mode_wor,
	lora_mode_cofg,
	lora_mode_sleep
};


/* lora模块寄存器结构体 */
typedef union{
	struct{
		uint8_t ADDH ;
		uint8_t ADDL ;
		uint8_t NETID ;
		uint8_t REG0 ;
		uint8_t REG1 ;
		uint8_t REG2 ;
		uint8_t REG3 ;
		uint8_t CRYPT_H ;
		uint8_t CRYPT_L ;
	}value;
	uint8_t word[9];
}lora_reg;


void lora_mode_config(enum lora_mode mode);
void lora_uart_init(void);
void lora_gpio_init(void);
void lora_host_config(void);
void lora_reg_config(lora_reg reg);
uint32_t lora_send_data(uint8_t* data,uint32_t len);
void lora_init(void);

#endif