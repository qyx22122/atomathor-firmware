#include "board.h"
#include "main.h"
#include "adc.h"
#include "crc.h"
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
  MX_CRC_Init();
  MX_ADC1_Init();
  MX_I2C1_Init();
  MX_USART1_UART_Init();
  MX_TIM1_Init();
  MX_TIM2_Init();
  MX_DAC1_Init();
  MX_LPTIM1_Init();
  
  SCB->VTOR = 0x08000000; // Bugfix, doesn't work without that (sets correct interrupt vector table)
  // DACs need to be started prior to use. That is not the same as HAL init!
  HAL_DAC_Start(&hdac1, DAC_CHANNEL_1);
  HAL_DAC_Start(&hdac1, DAC_CHANNEL_2);

  // ADC setup
    // Perform self calibration; should be done at startup and after significant temperature shange (eg. 10 °C)
    HAL_ADCEx_Calibration_Start(&hadc1);
    VREFBUF->CCR = 0x32;  // Experimentally determined calibration setting to ensure VrefBuf se to 2.5V is actually at 2.5V. Should be stored in EEPROM.

    // Configuration variable, will likely be removed later on
    ADC_ChannelConfTypeDef ADCcfg = {0};
    ADCcfg.Rank = ADC_REGULAR_RANK_1;
    ADCcfg.SamplingTime = ADC_SAMPLETIME_1CYCLE_5;
    ADCcfg.Channel = ADC_CHANNEL_10;
  
    // Set ADC sample time
    ADC1->SMPR =
        (ADC_SAMPLETIME_1CYCLE_5 << ADC_SMPR_SMP1_Pos) |    // SMP1 set sampling time, will be used for all cahnnels
        (ADC_SAMPLETIME_160CYCLES_5 << ADC_SMPR_SMP2_Pos) | // Excpet for those using a longer sampling time, listed in next line
        (1U << ADC_SMPR_SMPSEL12_Pos);  
}

