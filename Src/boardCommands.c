#include "board.h"
#include "boardCommands.h"
#include "analogFunctions.h"
#include "supportingFunctions.h"
#include "ratatoskr.h"
#include "commonMain.h"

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
    { info, "info"},
    #ifdef PSU
    { setDac, "setDac"},
    { readAdc, "readAdc"},
    { setPsu, "set"},
    { enablePsu, "enable"},
    #endif
    #ifdef SOLENOID
    { setSolenoid, "set"},
    { openSolenoid, "open"},
    { closeSolenoid, "close"},
    { isOpenSolenoid, "isOpen"},
    #endif
    #ifdef VACUUM
    { readAdc, "readAdc"},
    { checkPower, "pwr"},
    { readSensors, "sns"},
    { readSensorsRaw, "snsRaw"},
    #endif
    #ifdef MFC
    { setDac, "setDac"},
    { readAdc, "readAdc"},
    { setFlowMFC, "setFlow"},
    { readFlowMFC, "readFlow"},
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
            txcnt =  composeMSG(tx_buff, TX_BUFFER_SIZE, msgID, "ERROR: No command!");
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

        
    txcnt =  composeMSG(tx_buff, TX_BUFFER_SIZE, msgID, "ERROR: Invalid command!");
    transmitMessage();
    }

}

void help(char *splitCmd[MAX_PARAMS], int countOfParams, char ret[TX_BUFFER_SIZE]){
    char help_msg[TX_BUFFER_SIZE] = "Valid commands:";
    for(int i = 0; i < command_count; i++){
        strcat(help_msg, " ");
        strcat(help_msg, commands[i].name);
    }
    snprintf(ret, TX_BUFFER_SIZE, help_msg);
    return;
}

void ping(char *splitCmd[MAX_PARAMS], int countOfParams, char ret[TX_BUFFER_SIZE]){
  strcpy(ret, "pong");
}

const unsigned int compileYear = (__DATE__[7] - '0') * 1000 + (__DATE__[8] - '0') * 100 + (__DATE__[9] - '0') * 10 + (__DATE__[10] - '0');
const unsigned int compileMonth = (__DATE__[0] == 'J') ? ((__DATE__[1] == 'a') ? 1 : ((__DATE__[2] == 'n') ? 6 : 7))    // Jan, Jun or Jul
                                    : (__DATE__[0] == 'F') ? 2                                                              // Feb
                                    : (__DATE__[0] == 'M') ? ((__DATE__[2] == 'r') ? 3 : 5)                                 // Mar or May
                                    : (__DATE__[0] == 'A') ? ((__DATE__[1] == 'p') ? 4 : 8)                                 // Apr or Aug
                                    : (__DATE__[0] == 'S') ? 9                                                              // Sep
                                    : (__DATE__[0] == 'O') ? 10                                                             // Oct
                                    : (__DATE__[0] == 'N') ? 11                                                             // Nov
                                    : (__DATE__[0] == 'D') ? 12                                                             // Dec
                                    : 0;
const unsigned int compileDay = (__DATE__[4] == ' ') ? (__DATE__[5] - '0') : (__DATE__[4] - '0') * 10 + (__DATE__[5] - '0');

const char IsoDate[] =
{   compileYear/1000 + '0', (compileYear % 1000)/100 + '0', (compileYear % 100)/10 + '0', compileYear % 10 + '0',
    '-',  compileMonth/10 + '0', compileMonth%10 + '0',
    '-',  compileDay/10 + '0', compileDay%10 + '0',
    0
};

void info(char *splitCmd[MAX_PARAMS], int countOfParams, char ret[TX_BUFFER_SIZE]){
    snprintf(ret, TX_BUFFER_SIZE, "%s v%s %s %s", NAME, VERSION, IsoDate, __TIME__);
}


void readAdc(char *splitCmd[MAX_PARAMS], int countOfParams, char ret[TX_BUFFER_SIZE]){
    const int decimals = 3;

    if(countOfParams != 1){
        snprintf(ret, TX_BUFFER_SIZE, "ERROR: Incorrect number of parameters (required 1, got %d)", countOfParams);
        return;
    }
    
    if(strlen(splitCmd[1]) != 1){
        snprintf(ret, TX_BUFFER_SIZE, "ERROR: Parameter 1 must only be one character (required 1, got %d)", strlen(splitCmd[1]));
        return;
    }

    char channel = splitCmd[1][0];


    // Make sure that channel is valid
    if ((channel-'0') <= 7){
        float Vsns = getVoltage(channel-'0');
        snprintf(ret, TX_BUFFER_SIZE, "V%i = %i.%0*i V", (int)channel-'0', (int)Vsns, decimals, (int)getDecimals(Vsns, decimals));
    }
    else if ((channel == 't') || (channel == 'T')){
        float temperature = getTemperature(ADCmeasurements[6]);
        snprintf(ret, TX_BUFFER_SIZE, "T = %i.%0*i C", (int)temperature, decimals, (int)getDecimals(temperature, decimals));
    }
    else{
        snprintf(ret, TX_BUFFER_SIZE, "ERROR: Chennel should be '0'-'7' or 'T' (is '%c')\n", channel);
    }
    
}

#ifdef HAS_DAC
void setDac(char *splitCmd[MAX_PARAMS], int countOfParams, char ret[TX_BUFFER_SIZE]){

    if(countOfParams != 1){
        snprintf(ret, TX_BUFFER_SIZE, "ERROR: Incorrect number of parameters (required 1, got %d)", countOfParams);
        return;
    }
    int num = atoi(splitCmd[1]);
    
    // Sanity check for valid range
    if ((num<0) || (num>=(1<<12))){
        snprintf(ret, TX_BUFFER_SIZE, "ERROR: Parameter 1 out of range, must be [0,4095] (is %i)", num);
    }
    else {
        HAL_StatusTypeDef status;
        status  = HAL_DAC_SetValue(&hdac1, DAC_CHANNEL_1, DAC_ALIGN_12B_R, num);
        status |= HAL_DAC_SetValue(&hdac1, DAC_CHANNEL_2, DAC_ALIGN_12B_R, num);
        // This error handling if iffy at best
        if (status){
            snprintf(ret, TX_BUFFER_SIZE, "ERROR: Setting DAC returned an error (0x%x)", status);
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
    
    snprintf(ret, TX_BUFFER_SIZE, "V1 = %i.%0*i V, V2 = %i.%0*i V",
                (int)Vsns1, decimals, (int)getDecimals(Vsns1, decimals),
                (int)Vsns2, decimals, (int)getDecimals(Vsns2, decimals));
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

    snprintf(ret, TX_BUFFER_SIZE,  "id1 = %i.%0*ik, V1 = %i.%0*iV, id2 = %i.%0*ik, V2 = %i.%0*iV", 
                (int)id1, decimals, (int)getDecimals(id1, decimals),
                (int)Vsns1, decimals, (int)getDecimals(Vsns1, decimals),
                (int)id2, decimals, (int)getDecimals(id2, decimals),
                (int)Vsns2, decimals, (int)getDecimals(Vsns2, decimals)); //TODO why doesn't this work if I add two characters. myb it's the Python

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


// PSU
#ifdef HAS_DAC
void setPsu(char *splitCmd[MAX_PARAMS], int countOfParams, char ret[TX_BUFFER_SIZE]){
    const int decimals = 3;
    if(countOfParams != 2){
        snprintf(ret, TX_BUFFER_SIZE, "ERROR: Incorrect number of parameters (required 2, got %d)", countOfParams);
        return;
    }
    if(strlen(splitCmd[1]) != 1){
        snprintf(ret, TX_BUFFER_SIZE, "ERROR: Parameter 1 must only be one character (required 1, got %d)", strlen(splitCmd[1]));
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
        dacValue *= 0.895; // Corection factor
        channel = DAC_CHANNEL_1;
        unit = 'V';
    } else if(selector == 'I'){
        dacValue = value*4095/166; // Converts 0-166 -> 0-4095
        channel = DAC_CHANNEL_2;
        unit = 'A';
    } else {
        snprintf(ret, TX_BUFFER_SIZE, "ERROR: Invalid parameter 1 (must be U or I, got %c)", splitCmd[1][0]);
        return;
    }

    if ((dacValue<0) || (dacValue>=(1<<12))){
        snprintf(ret, TX_BUFFER_SIZE, "ERROR: Parameter 2 out of range, must be [0,%d] (is %i.%0*i)", (selector == 'U')? 12 : 166, (int)value, decimals, (int)getDecimals(value, decimals));
        return;
    }

    status = HAL_DAC_SetValue(&hdac1, channel, DAC_ALIGN_12B_R, dacValue);

    if (status){
        snprintf(ret, TX_BUFFER_SIZE, "ERROR: Setting DAC returned an error (0x%x)", status);
    } else {
        snprintf(ret, TX_BUFFER_SIZE, "DAC channal %c set to %ld PSU set to %c = %i.%0*i %c", selector, dacValue, selector, (int)value, decimals, (int)getDecimals(value, decimals), unit);
    }
}

void enablePsu(char *splitCmd[MAX_PARAMS], int countOfParams, char ret[TX_BUFFER_SIZE]){
   if(countOfParams != 1){
        snprintf(ret, TX_BUFFER_SIZE, "ERROR: Incorrect number of parameters (required 1, got %d)", countOfParams);

        return;
    }
    
    if(!strcmp(splitCmd[1], "true")){
        LL_GPIO_ResetOutputPin(OUT_EN_GPIO_Port, OUT_EN_Pin);
        snprintf(ret, TX_BUFFER_SIZE, "Output enabled");
    } else if(!strcmp(splitCmd[1], "false")){
        LL_GPIO_SetOutputPin(OUT_EN_GPIO_Port, OUT_EN_Pin);
        snprintf(ret, TX_BUFFER_SIZE, "Output disabled");
    } else{
        snprintf(ret, TX_BUFFER_SIZE, "ERROR: Parameter should be true or false (got %s)", splitCmd[1]);
    }

}
#endif

// SOLENOID
void setSolenoid(char *splitCmd[MAX_PARAMS], int countOfParams, char ret[TX_BUFFER_SIZE]){
    if(countOfParams != 2){
        snprintf(ret, TX_BUFFER_SIZE, "ERROR: Incorrect number of parameters (required 2, got %d)", countOfParams);
        return;
    }
    
    uint16_t selector = atoi(splitCmd[1]);
    uint16_t value = atoi(splitCmd[2]);

    if ((value<0) || (value>=0xffff)){
        snprintf(ret, TX_BUFFER_SIZE, "ERROR: Parameter 2 out of range, must be [0,65535] (is %d)", value);
        return;
    }

    for(int i = 0; i < 8; i++){
        if(selector == i+1){
            *TIMs[i] = value;
        }
    }
    if(selector < 1 || selector > 8){
        snprintf(ret, TX_BUFFER_SIZE, "ERROR: Invalid parameter 1 (must [1,8], got %d)", selector);
        return;
    }
    snprintf(ret, TX_BUFFER_SIZE, "Set channle %d to %d", selector, value);
}

void openSolenoid(char *splitCmd[MAX_PARAMS], int countOfParams, char ret[TX_BUFFER_SIZE]){
    if(countOfParams != 2){
        snprintf(ret, TX_BUFFER_SIZE, "ERROR: Incorrect number of parameters (required 2, got %d)", countOfParams);
        return;
    }
    //TODO: errors bitte end_value_procentage
    uint16_t selector = atoi(splitCmd[1]);

    float end_value_procentage = atoi(splitCmd[2])/100.0;

    uint16_t end_value = end_value_procentage * 0xffff;

    uint32_t t = 500;

    if(selector < 1 || selector > 8){
        snprintf(ret, TX_BUFFER_SIZE, "ERROR: Invalid parameter 1 (must [1,8], got %d)", selector);
        return;
    }

    for(int i = 0; i < 8; i++){
        if(selector == i+1){
            *TIMs[i] = 0xffff;
            OnTimes[i] = HAL_GetTick() + t;
            end_values[i] = end_value;
        }
    }
    snprintf(ret, TX_BUFFER_SIZE, "Opened valve %d", selector);
}

void closeSolenoid(char *splitCmd[MAX_PARAMS], int countOfParams, char ret[TX_BUFFER_SIZE]){
    if(countOfParams != 1){
        snprintf(ret, TX_BUFFER_SIZE, "ERROR: Incorrect number of parameters (required 1, got %d)", countOfParams);
        return;
    }
    
    uint16_t selector = atoi(splitCmd[1]);

    for(int i = 0; i < 8; i++){
        if(selector == i+1){
            *TIMs[i] = 0x0;
            OnTimes[i] = 0;
        }
    }
    if(selector < 1 || selector > 8){
        snprintf(ret, TX_BUFFER_SIZE, "ERROR: Invalid parameter 1 (must [1,8], got %d)", selector);
        return;
    }
    snprintf(ret, TX_BUFFER_SIZE, "Closed valve %d", selector);
}

void isOpenSolenoid(char *splitCmd[MAX_PARAMS], int countOfParams, char ret[TX_BUFFER_SIZE]){
    if(countOfParams != 1){
        snprintf(ret, TX_BUFFER_SIZE, "ERROR: Incorrect number of parameters (required 1, got %d)", countOfParams);
        return;
    }
    
    uint16_t selector = atoi(splitCmd[1]);
    uint16_t status = 0;

    for(int i = 0; i < 8; i++){
        if(selector == i+1){
            status = *TIMs[i];
        }
    }
    if(selector < 1 || selector > 8){
        snprintf(ret, TX_BUFFER_SIZE, "ERROR: Invalid parameter 1 (must [1,8], got %d)", selector);
        return;
    }
    snprintf(ret, TX_BUFFER_SIZE, "%s", status != 0 ? "true" : "false");
}

// MFC
#ifdef HAS_DAC
void setFlowMFC(char *splitCmd[MAX_PARAMS], int countOfParams, char ret[TX_BUFFER_SIZE]){
    const int decimals = 3;
    if(countOfParams != 2){
        snprintf(ret, TX_BUFFER_SIZE, "ERROR: Incorrect number of parameters (required 2, got %d)", countOfParams);
        return;
    }
    

    double value = atof(splitCmd[2]);
    char selector = atoi(splitCmd[1]);
    HAL_StatusTypeDef status;
    int32_t dacValue;
    uint32_t channel;
    // TODO: must be tested
    if(selector == 1){
        dacValue = value*4095; // Converts 0-1 -> 0-4095r
        channel = DAC_CHANNEL_1;
    } else if(selector == 2){
        dacValue = value*4095; // Converts 0-1 -> 0-4095
        channel = DAC_CHANNEL_2;
    } else {
        snprintf(ret, TX_BUFFER_SIZE, "ERROR: Invalid parameter 1 (must be 1 or 2, got %d)", selector);
        return;
    }

    if ((dacValue<0) || (dacValue>=(1<<12))){
        snprintf(ret, TX_BUFFER_SIZE, "ERROR: Parameter 2 out of range, must be [0,1] (is %i.%0*i)", (int)value, decimals, (int)getDecimals(value, decimals));
        return;
    }

    status = HAL_DAC_SetValue(&hdac1, channel, DAC_ALIGN_12B_R, dacValue);

    if (status){
        snprintf(ret, TX_BUFFER_SIZE, "ERROR: Setting DAC returned an error (0x%x)", status);
    } else {
        snprintf(ret, TX_BUFFER_SIZE, "MFC %d set to %i.%0*i", selector, (int)value, decimals, (int)getDecimals(value, decimals));
    }
}
#endif

void readFlowMFC(char *splitCmd[MAX_PARAMS], int countOfParams, char ret[TX_BUFFER_SIZE]){
    const int decimals = 3;

    if(countOfParams != 1){
        snprintf(ret, TX_BUFFER_SIZE, "ERROR: Incorrect number of parameters (required 1, got %d)", countOfParams);
        return;
    }
    

    char selector = atoi(splitCmd[1]);
    float Vsns = 0;


    // selector = 1 => channel = 5
    // selector = 2 => channel = 4
    // Vsns must be multiplied by 2
    if (selector == 1){
        Vsns = getVoltage(5)*2; 
    }
    else if (selector == 2){
        Vsns = getVoltage(4)*2;
    }
    else{
        snprintf(ret, TX_BUFFER_SIZE, "ERROR: Parameter 2 out of range, must be 1 or 2 (is '%c')", selector);
        return;
    }
    //TODO convert to sccm
    snprintf(ret, TX_BUFFER_SIZE, "%i.%0*i V", (int)Vsns, decimals, (int)getDecimals(Vsns, decimals));
    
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
