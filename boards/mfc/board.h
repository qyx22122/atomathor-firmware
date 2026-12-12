#ifndef BOARD_H
#define BOARD_H

#define MFC
#define ADDR "M1"
#define NAME "Mass Flow Controller"
#define HAS_DAC

#include "adc.h"
//#include "crc.h" TODO
#include "dac.h"
#include "i2c.h"
#include "lptim.h"
#include "tim.h"
#include "usart.h"
#include "gpio.h"


extern ADC_HandleTypeDef hadc1;
extern I2C_HandleTypeDef hi2c1;
extern LPTIM_HandleTypeDef hlptim1;
extern TIM_HandleTypeDef htim1;
extern TIM_HandleTypeDef htim2;
extern UART_HandleTypeDef huart1;

extern ADC_ChannelConfTypeDef ADCcfg;




void board_init();


#endif /* BOARD_H */
