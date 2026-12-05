#include "TitanIoT.h"

TitanIoT::TitanIoT(uint32_t baudRate, uint32_t myExt) {
    Serial.begin(baudRate);
    _myExt = myExt;
}

void TitanIoT::sendPacket(uint8_t cmd, uint32_t targetExt, const char* payload, uint16_t plen) {
    uint8_t header[24] = {0};
    
    // Magic Signature 0x5442
    header[0] = 0x54;
    header[1] = 0x42;
    // Version 2
    header[2] = 0x02;
    // Command
    header[3] = cmd;
    
    // Sender Ext (Big Endian)
    header[4] = (_myExt >> 24) & 0xFF;
    header[5] = (_myExt >> 16) & 0xFF;
    header[6] = (_myExt >> 8) & 0xFF;
    header[7] = _myExt & 0xFF;
    
    // Target Ext (Big Endian)
    header[8] = (targetExt >> 24) & 0xFF;
    header[9] = (targetExt >> 16) & 0xFF;
    header[10] = (targetExt >> 8) & 0xFF;
    header[11] = targetExt & 0xFF;
    
    // Payload Len (Big Endian)
    uint32_t payloadLen32 = plen;
    header[12] = (payloadLen32 >> 24) & 0xFF;
    header[13] = (payloadLen32 >> 16) & 0xFF;
    header[14] = (payloadLen32 >> 8) & 0xFF;
    header[15] = payloadLen32 & 0xFF;
    
    // Seq No (0 for simple IoT)
    header[16] = 0; header[17] = 0; header[18] = 0; header[19] = 0;
    
    // Session ID (0 for simple IoT)
    header[20] = 0; header[21] = 0;
    
    // Flags and Checksum
    header[22] = 0; header[23] = 0;
    
    Serial.write(header, 24);
    if (plen > 0 && payload != nullptr) {
        Serial.write((const uint8_t*)payload, plen);
    }
}

void TitanIoT::call(uint32_t targetExt, const char* mediaType) {
    uint16_t len = 0;
    while(mediaType[len] != '\0') len++;
    sendPacket(0x10, targetExt, mediaType, len);
}

void TitanIoT::sendData(uint32_t targetExt, const char* data) {
    uint16_t len = 0;
    while(data[len] != '\0') len++;
    sendPacket(0x15, targetExt, data, len); // 0x15 for VIDEO_FRAME / fast data broadcast
}
