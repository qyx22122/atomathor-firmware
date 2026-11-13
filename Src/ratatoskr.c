#include "ratatoskr.h"
#include "crcR.h"
#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int parseMSG(char *rx_buff, size_t rx_size, char addr[2], uint16_t *msgID, char *ret_buf) {
  if (rx_buff[0] != '@' || strncmp(rx_buff + ADDR_OFFSET, addr, 2))
    return 0;
  size_t len = 0;
  while (len < rx_size && rx_buff[len] != '|')
    len++;
  if (len >= rx_size)
    return 0;

  char msgCRC[2];
  strncpy(msgCRC,rx_buff+len+1, 2); 
  uint8_t crc = crc8(0, (uint8_t *)rx_buff, len);
  if ((uint8_t)strtol(msgCRC, NULL, 16) != crc)
    return 0;

  *msgID = (uint16_t)rx_buff[MSGID_OFFSET] << 8 |
           (uint16_t)rx_buff[MSGID_OFFSET + 1];

  strncpy(ret_buf, rx_buff + MSG_OFFSET, len - MSG_OFFSET);

  return 1;
};

int composeMSG(char *tx_buff, size_t tx_size, uint16_t msgID, char *msg) {
  char crcText[tx_size];
  size_t len = snprintf(crcText, tx_size - 4, "!%c%c %s",
                        (char)((msgID >> 8) & 0xff), (char)(msgID & 0xff), msg);
  uint8_t crc = crc8(0, (uint8_t *)crcText, len);
  return snprintf(tx_buff, tx_size, "%s|%x\n", crcText, crc);
}
int splitCommand(char *str, size_t maxParms, char *splitCmd[maxParms], size_t rx_size) {
  char *separators = " \t,;\n\r";

  // Sets the counters
  int i = 0;           // Counts chars in str
  int paramsCount = 0; // Counts the number of parameters found

  // Skips all separators found at the start of the input string
  while (isSeparator(str[i], separators) && i < rx_size)
    i++;

  // Check if there is any command, if not returns -1 to signal an error
  if (!str[i] || i >= rx_size)
    return -1;

  // Sets first element of splitCmd to a pointer to the real start of the input
  // string
  splitCmd[0] = str + i;

  while (
      str[i] && i < rx_size &&
      paramsCount <
          maxParms) { // Loops until it goes out of bounds or finds a null
                        // terminator or finds the maximum number of parameters
    if (isSeparator(str[i], separators)) {
      str[i] =
          '\0'; // Replaces the first separator encountered with null terminator

      // Skips all following separators until it finds the next parameter or
      // goes out of bounds
      do {
        i++;
      } while (isSeparator(str[i], separators) && i < rx_size);

      // Breaks if it finds a null terminator or goes out of bounds
      if (!str[i] || i >= rx_size)
        break;

      paramsCount++;
      splitCmd[paramsCount] =
          str + i; // Adds the next parameter pointer to params
    }
    i++;
  }
  return paramsCount;
}

bool isSeparator(char c, char *separators){
    int i = 0;
    while(separators[i]){
        if(c == separators[i]) return true;
        i++;
    }
    return false;
}

void ping(char *splitCmd[MAX_PARAMS], int countOfParams, char ret[TX_BUFFER_SIZE]){
  strcpy(ret, "pong");
}
