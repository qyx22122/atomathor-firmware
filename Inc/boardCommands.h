#ifndef BOARDCOMMANDS_H
#define BOARDCOMMANDS_H

#include <stdint.h>

#define TX_BUFFER_SIZE 128
#define RX_BUFFER_SIZE 128
#define MAX_PARAMS 8



void USART_IRQ_Handler(void);


void processCommand(void);

void help(char *splitCmd[MAX_PARAMS], int countOfParams, char ret[TX_BUFFER_SIZE]);
void ping(char *splitCmd[MAX_PARAMS], int countOfParams, char ret[TX_BUFFER_SIZE]);
void info(char *splitCmd[MAX_PARAMS], int countOfParams, char ret[TX_BUFFER_SIZE]);

void readAdc(char *splitCmd[MAX_PARAMS], int countOfParams, char ret[TX_BUFFER_SIZE]);
void setDac(char *splitCmd[MAX_PARAMS], int countOfParams, char ret[TX_BUFFER_SIZE]);

void checkPower(char *splitCmd[MAX_PARAMS], int countOfParams, char ret[TX_BUFFER_SIZE]);
void readSensors(char *splitCmd[MAX_PARAMS], int countOfParams, char ret[TX_BUFFER_SIZE]);
void readSensorsRaw(char *splitCmd[MAX_PARAMS], int countOfParams, char ret[TX_BUFFER_SIZE]);

void setPsu(char *splitCmd[MAX_PARAMS], int countOfParams, char ret[TX_BUFFER_SIZE]);
void enablePsu(char *splitCmd[MAX_PARAMS], int countOfParams, char ret[TX_BUFFER_SIZE]);

void setSolenoid(char *splitCmd[MAX_PARAMS], int countOfParams, char ret[TX_BUFFER_SIZE]);
void openSolenoid(char *splitCmd[MAX_PARAMS], int countOfParams, char ret[TX_BUFFER_SIZE]);
void closeSolenoid(char *splitCmd[MAX_PARAMS], int countOfParams, char ret[TX_BUFFER_SIZE]);
void isOpenSolenoid(char *splitCmd[MAX_PARAMS], int countOfParams, char ret[TX_BUFFER_SIZE]);

void setFlowMFC(char *splitCmd[MAX_PARAMS], int countOfParams, char ret[TX_BUFFER_SIZE]);
void readFlowMFC(char *splitCmd[MAX_PARAMS], int countOfParams, char ret[TX_BUFFER_SIZE]);

int readPirani(float readings[4]);
float readResistance(float voltage);
void transmitMessage(void);

#endif
