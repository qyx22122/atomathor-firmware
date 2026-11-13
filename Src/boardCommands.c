#include "board.h"
#include "boardCommands.h"
#include "analogFunctions.h"
#include "supportingFunctions.h"
#include "ratatoskr.h"
#include "common_main.h"

#include "stm32g051xx.h"
#include "stm32g0xx_hal.h"

#include <stdint.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>
#include <math.h>



#define MIN(a,b) (((a)<(b))?(a):(b))
#define MAX(a,b) (((a)>(b))?(a):(b))

// Internal temperature sensor calibration parameters
#define TS_CAL1_TEMP    30.0f      // °C
#define TS_CAL2_TEMP    130.0f     // °C
#define TS_CAL1_ADDR    ((uint16_t *)0x1FFF75A8)
#define TS_CAL2_ADDR    ((uint16_t *)0x1FFF75CA)

char tx_buff[TX_BUFFER_SIZE];
int txidx, txcnt;
uint8_t TxCmdBusy;

char rx_buff[RX_BUFFER_SIZE];
int rxidx, rxcnt;
uint8_t commandReceived;


static const Command commands[] = {
    { help, "help"},
    { ping, "ping"},
    #ifdef PSU
    { setDac, "setDac"},
    { readAdc, "readAdc"},
    { set_psu, "set"},
    { enable_psu, "enable"},
    #endif
    #ifdef SOLENOID
    { set_solenoid, "set"},
    { open_solenoid, "open"},
    { close_solenoid, "close"},
    #endif
    #ifdef VACUUM
    { readAdc, "readAdc"},
    { checkPower, "pwr"},
    { readSensors, "sns"},
    { readSensorsRaw, "snsRaw"},
    #endif
};


static const int command_count = sizeof(commands) / sizeof(commands[0]);

void USART_IRQ_Handler(void){
    uint32_t isrflags   = USART1->ISR;

    uint32_t errorflags;

    uint8_t data;

    /* If no error occurs */
    errorflags = (isrflags & (uint32_t)(USART_ISR_PE | USART_ISR_FE | USART_ISR_ORE | USART_ISR_NE | USART_ISR_RTOF));
    if (errorflags){
        // manage errors
    }
    
    // Rx Flag & Rx interrupts enabled
    if ((USART1->ISR & USART_ISR_RXNE_RXFNE) && (USART1->CR1 |= USART_CR1_RXNEIE_RXFNEIE)){
        data = USART1->RDR;
        // USART1->TDR = data; // Loopback
        rx_buff[rxidx] = data;
        if (data == '\n'){
            rx_buff[rxidx] = 0;
            commandReceived = 1;
        }
        rxidx++;
        rxcnt++;
        if (rxidx >= RX_BUFFER_SIZE){
            // TODO Handle buffer overflow
            commandReceived = 1;
        }
    }

    // Tx flag & Tx interrupts enabled
    if ((USART1->ISR & USART_ISR_TXE_TXFNF) && (USART1->CR1 & USART_CR1_TXEIE_TXFNFIE)){
        // Copy data from Tx buffer into Tx register until all data is transferred, then disable Tx interrupts
        USART1->TDR = tx_buff[txidx];
        txidx++;
        // Stop when there is no more data to transmit or when the enxt character is \0
        if ((txidx >= txcnt) || (tx_buff[txidx] == 0)){
            USART1->CR1 &= ~USART_CR1_TXEIE_TXFNFIE;    // Disable Tx interrupts
        }

    }

    USART1->ICR = -1; // Clear all interrupt flags, unsafe, but gets the job done
}

void processCommand(void){

    char *splitCmd[MAX_PARAMS] = {0};
    char msg[RX_BUFFER_SIZE] = {0};
    char ret[TX_BUFFER_SIZE] = {0};
    uint16_t msgID;
    char addr[] = ADDR;


    if(commandReceived){
        if(!parseMSG(rx_buff, rxcnt, addr, &msgID, msg)){
            rxcnt = 0;
            rxidx = 0;
            commandReceived = 0;
            return;
        }
        int numOfParams = splitCommand(msg, MAX_PARAMS, splitCmd, RX_BUFFER_SIZE);
        if(numOfParams == -1){
            txcnt =  composeMSG(tx_buff, TX_BUFFER_SIZE, msgID, "E: No command!");
            transmitMessage();
            return;
        }
        for(int i = 0; i < command_count; i++){
            if(strcmp(splitCmd[0], commands[i].name) == 0){
                commands[i].cmd(splitCmd, numOfParams, ret);
                txcnt = composeMSG(tx_buff, TX_BUFFER_SIZE, msgID, ret);
                transmitMessage();
                return;
            }
        }

        
    txcnt =  composeMSG(tx_buff, TX_BUFFER_SIZE, msgID, "E: Invalid command!");
    transmitMessage();
    }

}

void help(char *splitCmd[MAX_PARAMS], int countOfParams, char ret[TX_BUFFER_SIZE]){
    const char *help_msg = "Valid commands: help, ping, readAdc, pwr, sns, snsRaw";
    snprintf(ret, TX_BUFFER_SIZE, help_msg);
    return;
}

void readAdc(char *splitCmd[MAX_PARAMS], int countOfParams, char ret[TX_BUFFER_SIZE]){
    const int decimals = 3;

    if(countOfParams != 1){
        snprintf(ret, TX_BUFFER_SIZE, "E: Incorrect number of parameters (required 1, got %d)", countOfParams);
        return;
    }
    
    if(strlen(splitCmd[1]) != 1){
        snprintf(ret, TX_BUFFER_SIZE, "E: Parameter 1 must only be one character (required 1, got %d)", strlen(splitCmd[1]));
        return;
    }

    char channel = splitCmd[1][0];


    // Make sure that channel is valid
    if ((channel-'0') <= 7){
        float Vsns = getVoltage(channel-'0');
        snprintf(ret, TX_BUFFER_SIZE, "V%i = %i.%0*i V\n", (int)channel-'0', (int)Vsns, decimals, (int)getDecimals(Vsns, decimals));
    }
    else if ((channel == 't') || (channel == 'T')){
        float temperature = getTemperature(ADCmeasurements[6]);
        snprintf(ret, TX_BUFFER_SIZE, "T = %i.%0*i C\n", (int)temperature, decimals, (int)getDecimals(temperature, decimals));
    }
    else{
        snprintf(ret, TX_BUFFER_SIZE, "Chennel should be '0'-'7' or 'T' (is '%c')\n", channel);
    }
    
}

#ifdef HAS_DAC
void setDac(char *splitCmd[MAX_PARAMS], int countOfParams, char ret[TX_BUFFER_SIZE]){

    if(countOfParams != 1){
        snprintf(ret, TX_BUFFER_SIZE, "E: Incorrect number of parameters (required 1, got %d)", countOfParams);
        return;
    }
    int num = atoi(splitCmd[1]);
    
    // Sanity check for valid range
    if ((num<0) || (num>=(1<<12))){
        snprintf(ret, TX_BUFFER_SIZE, "Parameter 1 out of range, must be [0,4095] (is %i)", num);
    }
    else {
        HAL_StatusTypeDef status;
        status  = HAL_DAC_SetValue(&hdac1, DAC_CHANNEL_1, DAC_ALIGN_12B_R, num);
        status |= HAL_DAC_SetValue(&hdac1, DAC_CHANNEL_2, DAC_ALIGN_12B_R, num);
        // This error handling if iffy at best
        if (status){
            snprintf(ret, TX_BUFFER_SIZE, "Setting DAC returned an error (0x%x)", status);
        }
        else{
            snprintf(ret, TX_BUFFER_SIZE, "DACs set to %i", num);
        }
    }
}
#endif

void checkPower(char *splitCmd[MAX_PARAMS], int countOfParams, char ret[TX_BUFFER_SIZE]){
    const int decimals = 3;
    float Vsns1, Vsns2;

    Vsns1 = getVoltage(0) *11;
    Vsns2 = getVoltage(1) *11;
    
    snprintf(ret, TX_BUFFER_SIZE, "V1 = %i.%0*i V, V2 = %i.%0*i V\n", (int)Vsns1, decimals, (int)getDecimals(Vsns1, decimals), (int)Vsns2, decimals, (int)getDecimals(Vsns2, decimals));
}

void readSensors(char *splitCmd[MAX_PARAMS], int countOfParams, char ret[TX_BUFFER_SIZE]){
    const int decimals = 3;
    float Vsns1, Vsns2, id1, id2;

    float readings[4];
    readPirani(readings);

    Vsns1 = readings[0];
    Vsns2 = readings[1];
    id1 = readings[2];
    id2 = readings[3];

    snprintf(ret, TX_BUFFER_SIZE,  "id1 = %i.%0*ik, V1 = %i.%0*i V, id2 = %i.%0*ik, V2 = %i.%0*i V", 
                (int)id1, decimals, (int)getDecimals(id1, decimals),
                (int)Vsns1, decimals, (int)getDecimals(Vsns1, decimals),
                (int)id2, decimals, (int)getDecimals(id2, decimals),
                (int)Vsns2, decimals, (int)getDecimals(Vsns2, decimals));
}

void readSensorsRaw(char *splitCmd[MAX_PARAMS], int countOfParams, char ret[TX_BUFFER_SIZE]){
    const int decimals = 3;
    float Vsns1, Vsns2, id1, id2;

    float readings[4];
    readPirani(readings);

    Vsns1 = readings[0];
    Vsns2 = readings[1];
    id1 = readings[2];
    id2 = readings[3];

    snprintf(ret, TX_BUFFER_SIZE,  "id1=%i.%0*i;V1=%i.%0*i;id2=%i.%0*i;V2=%i.%0*i", 
                (int)id1, decimals, (int)getDecimals(id1, decimals),
                (int)Vsns1, decimals, (int)getDecimals(Vsns1, decimals),
                (int)id2, decimals, (int)getDecimals(id2, decimals),
                (int)Vsns2, decimals, (int)getDecimals(Vsns2, decimals));
}

int readPirani(float readings[4]){
    readings[0] = getVoltage(2)*4;  // Vsns1
    readings[1] = getVoltage(4)*4;  // Vsns2
    readings[2] = readResistance(getVoltage(3));    // id1 in kOhm
    readings[3] = readResistance(getVoltage(5));    // id2 in kOhm
    return 0;
}

float readResistance(float voltage){
    const float Vp = 3.3f;  // pullup voltage
    const float Rr = 10.f; // reference resisstor in kOhm
    const float Rp = 1.f;  // protection resistor in kOhm
    float resistance;

    resistance = Rr*voltage / (Vp-voltage) - Rp;
    return resistance;
}


// PSU
#ifdef HAS_DAC
void set_psu(char *splitCmd[MAX_PARAMS], int countOfParams, char ret[TX_BUFFER_SIZE]){
    const int decimals = 3;
    if(countOfParams != 2){
        snprintf(ret, TX_BUFFER_SIZE, "E: Incorrect number of parameters (required 2, got %d)", countOfParams);
        return;
    }
    if(strlen(splitCmd[1]) != 1){
        snprintf(ret, TX_BUFFER_SIZE, "E: Parameter 1 must only be one character (required 1, got %d)", strlen(splitCmd[1]));
        return;
    }

    double value = atof(splitCmd[2]);
    char selector = toupper(splitCmd[1][0]);
    HAL_StatusTypeDef status;
    int32_t dacValue;
    uint32_t channel;
    char unit;
    // TODO: must be tested
    if(selector == 'U'){
        dacValue = value*4095/12; // Converts 0-12 -> 0-4095
        channel = DAC_CHANNEL_1;
        unit = 'V';
    } else if(selector == 'I'){
        dacValue = value*4095/166; // Converts 0-166 -> 0-4095
        channel = DAC_CHANNEL_2;
        unit = 'A';
    } else {
        snprintf(ret, TX_BUFFER_SIZE, "E: Invalid parameter 1 (must be U or I, got %c)", splitCmd[1][0]);
        return;
    }

    if ((dacValue<0) || (dacValue>=(1<<12))){
        snprintf(ret, TX_BUFFER_SIZE, "Parameter 2 out of range, must be [0,%d] (is %i.%0*i)", (selector == 'U')? 12 : 166, (int)value, decimals, (int)getDecimals(value, decimals));
        return;
    }

    status = HAL_DAC_SetValue(&hdac1, channel, DAC_ALIGN_12B_R, dacValue);

    if (status){
        snprintf(ret, TX_BUFFER_SIZE, "Setting DAC returned an error (0x%x)", status);
    } else {
        snprintf(ret, TX_BUFFER_SIZE, "DAC channal %c set to %ldPSU set to %c = %i.%0*i %c", selector, dacValue, selector, (int)value, decimals, (int)getDecimals(value, decimals), unit);
    }
}

void enable_psu(char *splitCmd[MAX_PARAMS], int countOfParams, char ret[TX_BUFFER_SIZE]){
   if(countOfParams != 1){
        snprintf(ret, TX_BUFFER_SIZE, "E: Incorrect number of parameters (required 1, got %d)", countOfParams);

        return;
    }
    
    if(!strcmp(splitCmd[1], "true")){
        LL_GPIO_ResetOutputPin(OUT_EN_GPIO_Port, OUT_EN_Pin);
        snprintf(ret, TX_BUFFER_SIZE, "Output enabled");
    } else if(!strcmp(splitCmd[1], "false")){
        LL_GPIO_SetOutputPin(OUT_EN_GPIO_Port, OUT_EN_Pin);
        snprintf(ret, TX_BUFFER_SIZE, "Output disabled");
    } else{
        snprintf(ret, TX_BUFFER_SIZE, "Parameter should be true or false (got %s)", splitCmd[1]);
    }

}
#endif

// SOLENOID
void set_solenoid(char *splitCmd[MAX_PARAMS], int countOfParams, char ret[TX_BUFFER_SIZE]){
    if(countOfParams != 2){
        snprintf(ret, TX_BUFFER_SIZE, "E: Incorrect number of parameters (required 2, got %d)", countOfParams);
        return;
    }
    
    uint16_t selector = atoi(splitCmd[1]);
    uint16_t value = atoi(splitCmd[2]);

    if ((value<0) || (value>=0xffff)){
        snprintf(ret, TX_BUFFER_SIZE, "Parameter 2 out of range, must be [0,65535] (is %d)", value);
        return;
    }

    if(selector == 1){
        TIM1->CCR1 = value;
    } else if(selector == 2){
        TIM1->CCR2 = value;
    } else if(selector == 3){
        TIM1->CCR3 = value;
    } else if(selector == 4){
        TIM1->CCR4 = value;
    } else if(selector == 5){
        TIM2->CCR1 = value;
    }else if(selector == 6){
        TIM2->CCR2 = value;
    }else if(selector == 7){
        TIM2->CCR3 = value;
    }else if(selector == 8){
        TIM2->CCR4 = value;
    } else {
        snprintf(ret, TX_BUFFER_SIZE, "E: Invalid parameter 1 (must [1,8], got %d)", selector);
        return;
    }
    snprintf(ret, TX_BUFFER_SIZE, "Set channle %d to %d", selector, value);
}

void open_solenoid(char *splitCmd[MAX_PARAMS], int countOfParams, char ret[TX_BUFFER_SIZE]){
    if(countOfParams != 1){
        snprintf(ret, TX_BUFFER_SIZE, "E: Incorrect number of parameters (required 1, got %d)", countOfParams);
        return;
    }
    
    uint16_t selector = atoi(splitCmd[1]);

    uint32_t t = 500;

    // TODO: must be tested
    if(selector == 1){
        TIM1->CCR1 = 0xffff;
        Ton1 = HAL_GetTick() + t;
    } else if(selector == 2){
        TIM1->CCR2 = 0xffff;
        Ton2 = HAL_GetTick() + t;
    } else if(selector == 3){
        TIM1->CCR3 = 0xffff;
        Ton3 = HAL_GetTick() + t;
    } else if(selector == 4){
        TIM1->CCR4 = 0xffff;
        Ton4 = HAL_GetTick() + t;
    } else if(selector == 5){
        TIM2->CCR1 = 0xffff;
        Ton5 = HAL_GetTick() + t;
    }else if(selector == 6){
        TIM2->CCR2 = 0xffff;
        Ton6 = HAL_GetTick() + t;
    }else if(selector == 7){
        TIM2->CCR3 = 0xffff;
        Ton7 = HAL_GetTick() + t;
    }else if(selector == 8){
        TIM2->CCR4 = 0xffff;
        Ton8 = HAL_GetTick() + t;
    } else {
        snprintf(ret, TX_BUFFER_SIZE, "E: Invalid parameter 1 (must [1,8], got %d)", selector);
        return;
    }
    snprintf(ret, TX_BUFFER_SIZE, "Opened valve %d", selector);
}
void close_solenoid(char *splitCmd[MAX_PARAMS], int countOfParams, char ret[TX_BUFFER_SIZE]){
    if(countOfParams != 1){
        snprintf(ret, TX_BUFFER_SIZE, "E: Incorrect number of parameters (required 1, got %d)", countOfParams);
        return;
    }
    
    uint16_t selector = atoi(splitCmd[1]);

    // TODO: must be tested
    if(selector == 1){
        TIM1->CCR1 = 0;
        Ton1 = 0;
    } else if(selector == 2){
        TIM1->CCR2 = 0;
        Ton2 = 0;
    } else if(selector == 3){
        TIM1->CCR3 = 0;
        Ton3 = 0;
    } else if(selector == 4){
        TIM1->CCR4 = 0;
        Ton4 = 0;
    } else if(selector == 5){
        TIM2->CCR1 = 0;
        Ton5 = 0;
    }else if(selector == 6){
        TIM2->CCR2 = 0;
        Ton6 = 0;
    }else if(selector == 7){
        TIM2->CCR3 = 0;
        Ton7 = 0;
    }else if(selector == 8){
        TIM2->CCR4 = 0;
        Ton8 = 0;
    } else {
        snprintf(ret, TX_BUFFER_SIZE, "E: Invalid parameter 1 (must [1,8], got %d)", selector);
        return;
    }
    snprintf(ret, TX_BUFFER_SIZE, "Closed valve %d", selector);
}

void transmitMessage(void){
    // The user is expected to fill the tx_buff and set the number of Tx characters before calling this function.
    // Example:
    //      txcnt = snprintf(tx_buff, TX_BUFFER_SIZE, "Hello World!);
    txidx = 0;
    rxcnt = 0;
    rxidx = 0;
    commandReceived = 0;
    USART1->CR1 |= USART_CR1_TXEIE_TXFNFIE;  // Enable Tx interrupts; must be done after setting  indexes, otherwise buggy operation ensues.
}
