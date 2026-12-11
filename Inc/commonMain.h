#ifndef COMMON_MAIN_H
#define COMMON_MAIN_H

#define VERSION "0.0"

#include "stm32g0xx_hal.h"

#include "stm32g0xx_ll_crc.h"
#include "stm32g0xx_ll_rcc.h"
#include "stm32g0xx_ll_bus.h"
#include "stm32g0xx_ll_system.h"
#include "stm32g0xx_ll_exti.h"
#include "stm32g0xx_ll_cortex.h"
#include "stm32g0xx_ll_utils.h"
#include "stm32g0xx_ll_pwr.h"
#include "stm32g0xx_ll_dma.h"
#include "stm32g0xx_ll_gpio.h"


extern uint16_t ADC_VAL[8];

extern uint32_t OnTimes[8];
extern uint16_t end_values[8];
extern volatile uint32_t* TIMs[8];

#endif /* COMMON_MAIN_H */
