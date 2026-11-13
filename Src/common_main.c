#include "common_main.h"
#include "board.h"
#include "eeprom.h"
#include "boardCommands.h"
#include "analogFunctions.h"
#include <stdint.h>
#include <string.h>


uint16_t ADC_VAL[8];

uint32_t Ton1 = 0;
uint32_t Ton2 = 0;
uint32_t Ton3 = 0;
uint32_t Ton4 = 0;
uint32_t Ton5 = 0;
uint32_t Ton6 = 0;
uint32_t Ton7 = 0;
uint32_t Ton8 = 0;
uint32_t OnTimes[8] = {0};
uint16_t end_values[8] = {0};

int main(void)
{

  board_init();

  HAL_StatusTypeDef status;
  uint16_t DACvalue = 0;

  // EEPROM setup
  uint8_t eeprom_writeData[32] = {0};
  uint8_t eeprom_readData[32] = {0};
  struct eeprom memory = {&hi2c1, 0xA0, 2, 32};

  // ADC setup
  setupADCs();

    // Enable interrupt based communication for RS485 (UART)
    // Enable auto baud rate; USARTn_RQR_ABBRQ must be set. It fires only once until "USARTn->ISR ABRF" flag is cleared, done by writing "USART1->RQR = USART_RQR_ABRRQ"
    // USART1->CR2 |= (1 << USART_CR2_ABREN_Pos) | (0x03 << USART_CR2_ABRMODE_Pos);  // Enable Auto Baud Rate and set it to mode 3 (detect 0x55, 'D')
    USART1->CR1 |= USART_CR1_RXNEIE_RXFNEIE;  // Enable Rx interrupts

  
  while (1)
  {
    // // DAC test to validate functionality; DACs are 12b
    // status = HAL_DAC_SetValue(&hdac1, DAC_CHANNEL_1, DAC_ALIGN_12B_R, DACvalue);
    // status = HAL_DAC_SetValue(&hdac1, DAC_CHANNEL_2, DAC_ALIGN_12B_R, DACvalue);
    // DACvalue += 1;
    // HAL_Delay(2);

    // // I2C scanner; finds connected devices;
    // volatile uint8_t foo;
    // for (int i=0; i<128; i++){
    //   status = HAL_I2C_IsDeviceReady(&hi2c1, (uint8_t)i<<1, 1, 100);
    //   if (status == HAL_OK){
    //     foo=i;
    //   }
    // }
    
    // // EEPROM test to validate the functionality
    // uint16_t address = 0;
    // uint16_t size = 4;
    // status = EEPROM_Write(memory, address, size, eeprom_writeData, 1000);
    // status = EEPROM_Read(memory, address, size, eeprom_readData, 1000);
    // HAL_Delay(2);

    // // ADC test for validation
    //   //ADCcfg.Channel = ADC_CHANNEL_TEMPSENSOR;
    //   //status = HAL_ADC_ConfigChannel(&hadc1, &ADCcfg);  // This function causes problems
    // // To Select channel, set the channel index define in oneHotdecode (or replace the function call and simply specify channel index).
    // // Position in sequencer can be specified as well, if that is used.
    // ADC1->CHSELR = (oneHotDecode(ADC_CHANNEL_TEMPSENSOR & 0x3FFFF) & 0xf) << ADC_CHSELR_SQ1_Pos; // decode one hot (mask additional info first), mask in case of an error, bitshift to the appropriate position
    // status = HAL_ADC_Start(&hadc1);
    // status = HAL_ADC_PollForConversion(&hadc1, 1);
    // ADCmsmnt = HAL_ADC_GetValue(&hadc1);

    // // Calculate voltage from ADC code
    // Vsns = ADCmsmnt*(2.5/(1<<16));

    // // Calculate the monitored 12V input (when the corresponding ADC channel is selected)
    // Vpwr = Vsns*11; // Vpwr passes through 100/10 resistor divider, this calculation ondoes that.

    // // Calculate temperature (long sample time, temp. sensor enabled, correct ADC channel selected). Not that the first few samples may be wrong.
    // temperature = (Vsns - (*TS_CAL1_ADDR *3./4096.)) *
    //               (TS_CAL2_TEMP - TS_CAL1_TEMP) / 
    //               ((*TS_CAL2_ADDR - *TS_CAL1_ADDR)*3./4096.) + 
    //               TS_CAL1_TEMP;
    
    // // Demonstrate GPIO output
    // LL_GPIO_SetOutputPin(OUT_EN_GPIO_Port, OUT_EN_Pin);
    // HAL_Delay(1000);
    // LL_GPIO_ResetOutputPin(OUT_EN_GPIO_Port, OUT_EN_Pin);
    // HAL_Delay(1000);
    
    // Call the command processing routine (RS485)
    //USART1->RQR = USART_RQR_ABRRQ;  // Reenable ABR for testing purposes
    processCommand();

    uint32_t t = HAL_GetTick();
    uint16_t end_value = 0x6000;

    if(Ton1 && Ton1 - t <= 0){
      Ton1 = 0;
      TIM1->CCR1 = end_value;
    }
    if(Ton2 && Ton2 - t <= 0){
      Ton2 = 0;
      TIM1->CCR2 = end_value;
    }
    if(Ton3 && Ton3 - t <= 0){
      Ton3 = 0;
      TIM1->CCR3 = end_value;
    }
    if(Ton4 && Ton4 - t <= 0){
      Ton4 = 0;
      TIM1->CCR4 = end_value;
    }
    if(Ton5 && Ton5 - t <= 0){
      Ton5 = 0;
      TIM2->CCR1 = end_value;
    }
    if(Ton6 && Ton6 - t <= 0){
      Ton6 = 0;
      TIM2->CCR2 = end_value;
    }
    if(Ton7 && Ton7 - t <= 0){
      Ton7 = 0;
      TIM2->CCR3 = end_value;
    }
    if(Ton8 && Ton8 - t <= 0){
      Ton8 = 0;
      TIM2->CCR4 = end_value;
    }
}
}
