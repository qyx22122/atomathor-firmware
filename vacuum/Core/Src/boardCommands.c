#include "boardCommands.h"
#include "analogFunctions.h"
#include "ratatoskr.h"
#include "main.h"
#include "stm32g051xx.h"
#include <stdint.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include "stm32g0xx_hal.h"
#include "supportingFunctions.h"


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
    { ping, "ping"},
    { readAdc, "readAdc"},
    { checkPower, "pwr"},
    { readSensors, "sns"},
    /* ... */
};

static const int command_count = sizeof(commands) / sizeof(commands[0]);

void USART_IRQ_Hnadler(void){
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
    char addr[] = "V1";

    char test[RX_BUFFER_SIZE] = {0};
    

    if(commandReceived){
        if(!parseMSG(rx_buff, rxcnt, addr, &msgID, msg)){
            rxcnt = 0;
            rxidx = 0;
            commandReceived = 0;
            return;
        }
        int numOfParams = splitCommand(msg, MAX_PARAMS, splitCmd, RX_BUFFER_SIZE);
        if(numOfParams == -1){
            txcnt =  snprintf(tx_buff, TX_BUFFER_SIZE, "E: No command found!");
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

        
    txcnt =  snprintf(tx_buff, TX_BUFFER_SIZE, "E: Invalide command!");
    transmitMessage();
    }

}

void readAdc(char *splitCmd[MAX_PARAMS], int countOfParams, char ret[TX_BUFFER_SIZE]){
    if(countOfParams != 1){
        snprintf(ret, TX_BUFFER_SIZE, "E: Incorrect number of parameters (required 1, got %d)", countOfParams);
        return;
    }
    
    if(strlen(splitCmd[1]) != 1){
        snprintf(ret, TX_BUFFER_SIZE, "E: Parameter 1 must only be one character (required 1, got %d)", strlen(splitCmd[1]));
        return;
    }

    char channel = splitCmd[1][0];

    uint8_t channelIdx = 0;

    // Make sure that channel is valid
    if ((channel == 'u') || (channel == 'U')){
        channel = 'u';
        channelIdx = 2;
    }
    else if ((channel == 'i') || (channel == 'I')){
        channel = 'i';
        channelIdx = 3;
    }
    else if ((channel == 't') || (channel == 'T')){
        channel = 't';
        channelIdx = 12;
    }
    else if ((channel == 'p') || (channel == 'P')){
        channel = 'p';
        channelIdx = 10;
    }
    else{
        snprintf(ret, TX_BUFFER_SIZE, "Chennel should be U, I, P, or T (is %c)", channel);
    }
    
    if (channelIdx) {
        HAL_StatusTypeDef status;
        uint16_t ADCmsmnt;
        float Vsns;

        ADC1->CHSELR = channelIdx << ADC_CHSELR_SQ1_Pos;
        status = HAL_ADC_Start(&hadc1);
        status |= HAL_ADC_PollForConversion(&hadc1, 10);
        ADCmsmnt = HAL_ADC_GetValue(&hadc1);
        // This error handling if iffy at best
        if (status){
            snprintf(ret, TX_BUFFER_SIZE, "Reading ADC failed with error 0x%x", status);
        }
        
        else{
            Vsns = ADCmsmnt*(2.5/(1<<16));
            // %f formatting can be enabled by adding "set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -u _printf_float")" to "cmake\gcc-arm-none-eabi.cmake", but it consumes 12 kB of FLASH
            if (channel == 'u'){
                // TODO add calibration and calculations
                snprintf(ret, TX_BUFFER_SIZE, "Vsns = %i.%0*i V", (int)Vsns, 2, (int)getDecimals(Vsns, 2));
            }
            else if (channel == 'i'){
                // TODO add calibration and calculations
                snprintf(ret, TX_BUFFER_SIZE, "Isns = %i.%0*i V", (int)Vsns, 2, (int)getDecimals(Vsns, 2));
            }
            if (channel == 'p'){
                // TODO add calibration and calculations
                Vsns = Vsns*11; // Vpwr passes through 100/10 resistor divider, this calculation ondoes that.
                snprintf(ret, TX_BUFFER_SIZE, "Main board supply is at %i.%0*i V", (int)Vsns, 2, (int)getDecimals(Vsns, 2));
            }
            else if (channel == 't'){
                float temperature;
                temperature = (Vsns - (*TS_CAL1_ADDR *3./4096.)) *
                (TS_CAL2_TEMP - TS_CAL1_TEMP) / 
                ((*TS_CAL2_ADDR - *TS_CAL1_ADDR)*3./4096.) + 
                TS_CAL1_TEMP;
                snprintf(ret, TX_BUFFER_SIZE, "MCU core temperature is %i.%0*i C", (int)temperature, 2, (int)getDecimals(temperature, 2));
            }
        }
    }
}

void checkPower(char *splitCmd[MAX_PARAMS], int countOfParams, char ret[TX_BUFFER_SIZE]){
    HAL_StatusTypeDef status = 0;
    uint16_t ADCmsmnt;
    float Vsns1, Vsns2;

    ADC1->CHSELR = 1 << ADC_CHSELR_SQ1_Pos; // Primary power is on ADC1
    status |= HAL_ADC_Start(&hadc1);
    status |= HAL_ADC_PollForConversion(&hadc1, 10);
    ADCmsmnt = HAL_ADC_GetValue(&hadc1);
    Vsns1 = ADCmsmnt*(2.5/(1<<16))*11;

    ADC1->CHSELR = 0 << ADC_CHSELR_SQ1_Pos; // Relay power is on ADC0
    status |= HAL_ADC_Start(&hadc1);
    status |= HAL_ADC_PollForConversion(&hadc1, 10);
    ADCmsmnt = HAL_ADC_GetValue(&hadc1);
    Vsns2 = ADCmsmnt*(2.5/(1<<16))*11;
    // This error handling if iffy at best
    if (status){
        snprintf(ret, TX_BUFFER_SIZE, "Reading ADC failed with error 0x%x", status);
    }
    
    snprintf(ret, TX_BUFFER_SIZE, "V1 = %i.%0*i V, V2 = %i.%0*i V", (int)Vsns1, 2, (int)getDecimals(Vsns1, 2), (int)Vsns2, 2, (int)getDecimals(Vsns2, 2));
}

void readSensors(char *splitCmd[MAX_PARAMS], int countOfParams, char ret[TX_BUFFER_SIZE]){
    float Vsns1, Vsns2, id1, id2;

    float readings[4];
    readPirani(readings);

    Vsns1 = readings[0];
    Vsns2 = readings[1];
    id1 = readings[2];
    id2 = readings[3];

    txcnt = snprintf(tx_buff, TX_BUFFER_SIZE,  "id1 = %i.%0*ik, V1 = %i.%0*i V, id2 = %i.%0*ik, V2 = %i.%0*i V\n", 
                (int)id1, 2, (int)getDecimals(id1, 2),
                (int)Vsns1, 2, (int)getDecimals(Vsns1, 2),
                (int)id2, 2, (int)getDecimals(id2, 2),
                (int)Vsns2, 2, (int)getDecimals(Vsns2, 2));
    
    transmitMessage();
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