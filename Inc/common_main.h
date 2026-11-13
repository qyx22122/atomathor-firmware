#ifndef COMMON_MAIN_H
#define COMMON_MAIN_H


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

extern uint32_t Ton1;
extern uint32_t Ton2;
extern uint32_t Ton3;
extern uint32_t Ton4;
extern uint32_t Ton5;
extern uint32_t Ton6;
extern uint32_t Ton7;
extern uint32_t Ton8;

#endif /* COMMON_MAIN_H */
