#ifndef FX3_HOST_SDK_STUBS_H
#define FX3_HOST_SDK_STUBS_H
/* Test doubles for SDK calls used by the actual I2cFunctions.c translation unit.
 * These are not SDK binaries, hardware emulation, or an ABI conformance claim. */
#include <stddef.h>
#include <stdint.h>
#define MAIN_H
#define CY_U3P_SUCCESS 0U
#define CY_U3P_ERROR_BAD_ARGUMENT 64U
#define I2cFunctions_c 7U
typedef uint32_t CyU3PReturnStatus_t;
typedef uint8_t CyBool_t;
typedef struct { uint8_t buffer[8]; uint8_t length; uint16_t ctrlMask; } CyU3PI2cPreamble_t;
typedef struct { uint32_t bitRate; uint32_t busTimeout; uint16_t dmaTimeout; CyBool_t isDma; } CyU3PI2cConfig_t;
typedef struct { uint8_t *buffer; uint16_t size; uint16_t count; uint16_t status; } CyU3PDmaBuffer_t;
typedef struct { int unused; } CyU3PDmaChannel;
typedef struct { uint32_t I2CRetryCount; uint32_t I2CBitRate; } BoardState;
CyU3PReturnStatus_t CyU3PUsbGetEP0Data(uint16_t, uint8_t *, uint16_t *);
CyU3PReturnStatus_t CyU3PI2cSetTimeout(uint32_t, uint32_t, uint32_t);
CyU3PReturnStatus_t CyU3PI2cReceiveBytes(CyU3PI2cPreamble_t *, uint8_t *, uint32_t, uint32_t);
CyU3PReturnStatus_t CyU3PI2cTransmitBytes(CyU3PI2cPreamble_t *, uint8_t *, uint32_t, uint32_t);
CyU3PReturnStatus_t CyU3PDmaChannelSetupSendBuffer(CyU3PDmaChannel *, CyU3PDmaBuffer_t *);
CyU3PReturnStatus_t CyU3PI2cDeInit(void);
CyU3PReturnStatus_t CyU3PI2cInit(void);
CyU3PReturnStatus_t CyU3PI2cSetConfig(CyU3PI2cConfig_t *, void *);
void CyU3PMemSet(uint8_t *, uint8_t, uint32_t);
void AdiLogError(uint32_t, uint32_t, CyU3PReturnStatus_t);
#endif
