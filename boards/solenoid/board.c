#include "board.h"
#include "main.h"
#include "adc.h"
//#include "crc.h" TODO
#include "dac.h"
#include "i2c.h"
#include "lptim.h"
#include "tim.h"
#include "usart.h"
#include "gpio.h"

void board_init(){
  
  HAL_Init();

  SystemClock_Config();

  MX_GPIO_Init();
  //MX_CRC_Init(); TODO
  MX_ADC1_Init();
  MX_I2C1_Init();
  MX_USART1_UART_Init();
  MX_TIM1_Init();
  MX_TIM2_Init();
  MX_DAC1_Init();
  MX_LPTIM1_Init();
  
  SCB->VTOR = 0x08000000; // Bugfix, doesn't work without that (sets correct interrupt vector table)
}

