#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>

#ifndef TX_BUFFER_SIZE
#define TX_BUFFER_SIZE 64
#endif
#ifndef RX_BUFFER_SIZE
#define RX_BUFFER_SIZE 64
#endif
#ifndef MAX_PARAMS
#define MAX_PARAMS 8
#endif
/*
  Master msg: @{addr, 2B} {msgID, 2B} {msg}|{crc}\n
  Response: !{msgID, 2B} {msg}|{crc}\n
*/

typedef void (*CommandFunc)(char *splitCmd[MAX_PARAMS], int countOfParams, char ret[TX_BUFFER_SIZE]);

typedef struct {
    CommandFunc cmd;
    const char *name;
} Command;

#define ADDR_OFFSET 1
#define MSGID_OFFSET 4
#define MSG_OFFSET 7

int parseMSG(char* rx_buff, size_t rx_size, char addr[2], uint16_t* msgID, char* ret_buf);
int composeMSG(char* tx_buff, size_t tx_size, uint16_t msgID, char* msg);
int splitCommand(char *str, size_t maxParms, char *splitCmd[maxParms], size_t rx_size);
bool isSeparator(char c, char *separators);
void ping(char *splitCmd[MAX_PARAMS], int countOfParams, char ret[TX_BUFFER_SIZE]);
