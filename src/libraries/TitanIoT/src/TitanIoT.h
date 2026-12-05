#ifndef TITAN_IOT_H
#define TITAN_IOT_H

#include <Arduino.h>

class TitanIoT {
private:
    uint32_t _myExt;
    
    void sendPacket(uint8_t cmd, uint32_t targetExt, const char* payload, uint16_t plen);

public:
    TitanIoT(uint32_t baudRate, uint32_t myExt);
    void call(uint32_t targetExt, const char* mediaType);
    void sendData(uint32_t targetExt, const char* data);
};

#endif
