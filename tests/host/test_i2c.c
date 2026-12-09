#include "sdk_stubs.h"
#include "I2cFunctions.h"
#include <stdio.h>
#include <string.h>

uint8_t USBBuffer[4096];
uint8_t BulkBuffer[12288];
CyU3PDmaBuffer_t ManualDMABuffer;
CyU3PDmaChannel ChannelToPC;
BoardState FX3State = {3, 400000};
static uint8_t command[4096], received[12288], transmitted[4096];
static uint16_t actual;
static uint32_t usb_calls, rx_calls, tx_calls, dma_calls, timeout_calls;
static uint32_t usb_error, i2c_error, timeout_error, dma_error, timeout_seen, tx_size;
static unsigned checks, failures;
#define CHECK(condition) do { checks++; if(!(condition)) { failures++; fprintf(stderr, "line %d: %s\n", __LINE__, #condition); } } while(0)

static void le32(uint8_t *p, uint32_t value)
{
    for(unsigned i = 0; i < 4; i++) p[i] = (uint8_t)(value >> (8U * i));
}

static void reset(uint32_t bytes, uint8_t preamble)
{
    memset(command, 0, sizeof(command));
    memset(USBBuffer, 0xCC, sizeof(USBBuffer));
    memset(BulkBuffer, 0xDD, sizeof(BulkBuffer));
    memset(received, 0, sizeof(received));
    usb_calls = rx_calls = tx_calls = dma_calls = timeout_calls = 0;
    usb_error = i2c_error = timeout_error = dma_error = 0;
    tx_size = timeout_seen = 0;
    le32(command, bytes);
    le32(command + 4, 25);
    command[8] = preamble;
    command[9] = 4;
    command[10] = 0x80;
    for(unsigned i = 0; i < preamble; i++) command[11 + i] = (uint8_t)(0x90U + i);
    actual = (uint16_t)(11U + preamble);
}

CyU3PReturnStatus_t CyU3PUsbGetEP0Data(uint16_t length, uint8_t *buffer, uint16_t *read)
{
    usb_calls++;
    CHECK(length <= sizeof(command));
    if(usb_error) return usb_error;
    *read = actual;
    memcpy(buffer, command, actual);
    return 0;
}
CyU3PReturnStatus_t CyU3PI2cSetTimeout(uint32_t read, uint32_t write, uint32_t flush)
{
    timeout_calls++;
    CHECK(read == write && write == flush);
    timeout_seen = read;
    return timeout_error;
}
CyU3PReturnStatus_t CyU3PI2cReceiveBytes(CyU3PI2cPreamble_t *p, uint8_t *buffer, uint32_t count, uint32_t retries)
{
    rx_calls++;
    CHECK(p->length >= 1 && p->length <= 8 && retries == 3);
    CHECK(count <= sizeof(BulkBuffer));
    for(uint32_t i = 0; i < count; i++) buffer[i] = (uint8_t)(0x90U + i);
    return i2c_error;
}
CyU3PReturnStatus_t CyU3PI2cTransmitBytes(CyU3PI2cPreamble_t *p, uint8_t *buffer, uint32_t count, uint32_t retries)
{
    tx_calls++;
    CHECK(p->length >= 1 && p->length <= 8 && retries == 3);
    CHECK(count <= sizeof(transmitted));
    memcpy(transmitted, buffer, count);
    tx_size = count;
    return i2c_error;
}
CyU3PReturnStatus_t CyU3PDmaChannelSetupSendBuffer(CyU3PDmaChannel *channel, CyU3PDmaBuffer_t *buffer)
{
    dma_calls++;
    CHECK(channel == &ChannelToPC && buffer->buffer == BulkBuffer);
    CHECK(buffer->count <= buffer->size && buffer->size == sizeof(BulkBuffer));
    memcpy(received, buffer->buffer, buffer->count);
    return dma_error;
}
CyU3PReturnStatus_t CyU3PI2cDeInit(void) { return 0; }
CyU3PReturnStatus_t CyU3PI2cInit(void) { return 0; }
CyU3PReturnStatus_t CyU3PI2cSetConfig(CyU3PI2cConfig_t *config, void *callback) { (void)config; (void)callback; return 0; }
void CyU3PMemSet(uint8_t *buffer, uint8_t value, uint32_t count) { memset(buffer, value, count); }
void AdiLogError(uint32_t file, uint32_t line, CyU3PReturnStatus_t status) { (void)file; (void)line; (void)status; }

static void parser_tests(void)
{
    for(unsigned preamble = 0; preamble <= 255; preamble++) {
        for(uint16_t length = 0; length <= 20; length++) {
            uint32_t timeout = 123, count = 456;
            CyU3PI2cPreamble_t parsed;
            uint8_t before[sizeof(parsed)];
            memset(&parsed, 0xA5, sizeof(parsed));
            memcpy(before, &parsed, sizeof(parsed));
            reset(0x89ABCDEFU, (uint8_t)preamble);
            memcpy(USBBuffer, command, sizeof(command));
            uint32_t index = I2CParseUSBBuffer(length, &timeout, &count, &parsed);
            if(preamble >= 1 && preamble <= 8 && length >= 11U + preamble) {
                CHECK(index == 11U + preamble && timeout == 25 && count == 0x89ABCDEFU);
                CHECK(parsed.length == preamble && parsed.ctrlMask == 0x8004);
                CHECK(memcmp(parsed.buffer, command + 11, preamble) == 0);
            } else {
                CHECK(index == 0 && timeout == 123 && count == 456);
                CHECK(memcmp(&parsed, before, sizeof(parsed)) == 0);
            }
        }
    }
    uint32_t timeout = 0, count = 0;
    CyU3PI2cPreamble_t parsed = {0};
    reset(4, 1);
    le32(command + 4, UINT32_MAX / 1000U);
    memcpy(USBBuffer, command, sizeof(command));
    CHECK(I2CParseUSBBuffer(12, &timeout, &count, &parsed) == 12);
    le32(USBBuffer + 4, UINT32_MAX / 1000U + 1U);
    CHECK(I2CParseUSBBuffer(12, &timeout, &count, &parsed) == 0);
    CHECK(I2CParseUSBBuffer(4097, &timeout, &count, &parsed) == 0);
    CHECK(I2CParseUSBBuffer(12, NULL, &count, &parsed) == 0);
}

static void read_tests(void)
{
    const uint32_t sizes[] = {1, 3, 4, 512, 12288};
    for(unsigned n = 0; n < sizeof(sizes) / sizeof(sizes[0]); n++) {
        reset(sizes[n], 8);
        CHECK(AdiI2CReadHandler(actual) == 0);
        CHECK(rx_calls == 1 && dma_calls == 1 && timeout_seen == 25000);
        CHECK(ManualDMABuffer.count == sizes[n]);
        for(uint32_t i = 0; i < sizes[n]; i++) CHECK(received[i] == (uint8_t)(0x90U + i));
    }
    for(uint16_t length = 0; length < 12; length++) {
        reset(1, 1);
        CHECK(AdiI2CReadHandler(length) == CY_U3P_ERROR_BAD_ARGUMENT && usb_calls == 0);
    }
    reset(4, 1);
    CHECK(AdiI2CReadHandler(4097) == CY_U3P_ERROR_BAD_ARGUMENT && usb_calls == 0);
    reset(12289, 1);
    CHECK(AdiI2CReadHandler(actual) == CY_U3P_ERROR_BAD_ARGUMENT && rx_calls == 0);
    reset(0, 1);
    CHECK(AdiI2CReadHandler(actual) == CY_U3P_ERROR_BAD_ARGUMENT && rx_calls == 0);
    reset(1, 8); actual = 12;
    CHECK(AdiI2CReadHandler(19) == CY_U3P_ERROR_BAD_ARGUMENT && rx_calls == 0);
    reset(4, 1); usb_error = 91;
    CHECK(AdiI2CReadHandler(actual) == 91 && rx_calls == 0 && dma_calls == 0);
    reset(4, 1); timeout_error = 92;
    CHECK(AdiI2CReadHandler(actual) == 92 && rx_calls == 0 && dma_calls == 0);
    reset(4, 1); i2c_error = 93;
    CHECK(AdiI2CReadHandler(actual) == 93 && rx_calls == 1 && dma_calls == 0);
    reset(4, 1); dma_error = 94;
    CHECK(AdiI2CReadHandler(actual) == 94 && dma_calls == 1);
}

static void write_tests(void)
{
    const uint32_t sizes[] = {0, 1, 4077};
    for(unsigned n = 0; n < sizeof(sizes) / sizeof(sizes[0]); n++) {
        reset(sizes[n], 8);
        for(uint32_t i = 0; i < sizes[n]; i++) command[19 + i] = (uint8_t)i;
        actual = (uint16_t)(19U + sizes[n]);
        CHECK(AdiI2CWriteHandler(actual) == 0);
        CHECK(tx_calls == 1 && tx_size == sizes[n]);
        CHECK(memcmp(transmitted, command + 19, sizes[n]) == 0);
    }
    reset(1, 1);
    CHECK(AdiI2CWriteHandler(actual) == CY_U3P_ERROR_BAD_ARGUMENT && tx_calls == 0);
    reset(UINT32_MAX, 1);
    CHECK(AdiI2CWriteHandler(actual) == CY_U3P_ERROR_BAD_ARGUMENT && tx_calls == 0);
    reset(0, 1); actual++;
    CHECK(AdiI2CWriteHandler(actual) == CY_U3P_ERROR_BAD_ARGUMENT && tx_calls == 0);
    reset(0, 1); i2c_error = 95;
    CHECK(AdiI2CWriteHandler(actual) == 95 && tx_calls == 1);
    reset(0, 1); timeout_error = 96;
    CHECK(AdiI2CWriteHandler(actual) == 96 && tx_calls == 0);
    reset(0, 1); usb_error = 97;
    CHECK(AdiI2CWriteHandler(actual) == 97 && tx_calls == 0);
    reset(0, 1);
    CHECK(AdiI2CWriteHandler(65535) == CY_U3P_ERROR_BAD_ARGUMENT && usb_calls == 0);
}

int main(int argc, char **argv)
{
    if(argc != 2) return 2;
    if(strcmp(argv[1], "parser") == 0) parser_tests();
    else if(strcmp(argv[1], "read") == 0) read_tests();
    else if(strcmp(argv[1], "write") == 0) write_tests();
    else return 2;
    printf("%s: %u assertions, %u failures; SDK calls are test doubles\n", argv[1], checks, failures);
    return failures ? 1 : 0;
}
