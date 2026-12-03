#include <stdlib.h>
#include <string.h>
#include "CB_crypto.h"
#include "CB_crypto256.h"
#include "CB_scr.h"
#include "ARMCM33_DSP_FP.h"

// Base address definitions
#define CRYPTO_BASE_ADDR           0x41080000
#define CRYPTO_CIPHER_CONTEXT_ADDR   (CRYPTO_BASE_ADDR + 0x4000)
#define CRYPTO_HASH_CONTEXT_ADDR     (CRYPTO_BASE_ADDR + 0x8000)

typedef struct
{
    __IO uint32_t IRQ_EN;
    __IO uint32_t IRQ_STAT;
    __IO uint32_t IRQ_CTRL;
    __IO uint32_t FIFO_STAT;
    __IO uint32_t SDMA_BRST_SZ;
    __IO uint32_t Reserved1[3];
    __IO uint32_t SRC_PTR;
    __IO uint32_t DST_PTR;
    __IO uint32_t OFFSET;
    __IO uint32_t PRE_AAD_LEN;
    __IO uint32_t POST_AAD_LEN;
    __IO uint32_t PROC_LEN;
    __IO uint32_t ICV_LEN;
    __IO uint32_t ICV_OFFSET;
    __IO uint32_t IV_OFFSET;
    __IO uint32_t SW_CTRL;
    __IO uint32_t AUX_INFO;
    __IO uint32_t CTRL;
    __IO uint32_t STAT_POP;
    __IO uint32_t STATUS;
    __IO uint32_t Reserved2[10];
    __IO uint32_t STAT_WD_CTRL;
    __IO uint32_t Reserved3[31];
    __IO uint32_t KEY_SZ;
    __IO uint32_t Reserved4[31];
    __IO uint32_t VERSION;
    __IO uint32_t VERSION_EXT;
    __IO uint32_t Reserved5[2];
    __IO uint32_t VERSION_EXT_2;
    __IO uint32_t VERSION_EXT_3;
    __IO uint32_t Reserved6[10];
    __IO uint32_t SECURE_CTRL;
    __IO uint32_t SECURE_CTX_RELEASE;
} CRYPTO_TypeDef;

static CRYPTO_TypeDef* CRYPTO = (CRYPTO_TypeDef*)CRYPTO_BASE_ADDR;
static CRYPTO_CIPHER_CONTEXT_TypeDef* CIPHER_CONTEXT = (CRYPTO_CIPHER_CONTEXT_TypeDef*)CRYPTO_CIPHER_CONTEXT_ADDR;
static CRYPTO_HASH_CONTEXT_TypeDef*   HASH_CONTEXT   = (CRYPTO_HASH_CONTEXT_TypeDef*)CRYPTO_HASH_CONTEXT_ADDR;

static uint32_t srcPointerData[3] __attribute__((section("SPECIFIC_CRYPTO256_SOURCE_RAM_DATA")));
static uint32_t dstPointerData[3] __attribute__((section("SPECIFIC_CRYPTO256_DESTINATION_RAM_DATA")));

static volatile uint32_t startCpuCycleCount;

// =============================================================================================
void CB_CRYPTO_AES_256_ECB(enEncryptDecrypt enEncryptDecrypt, uint8_t* in, uint8_t* out, uint8_t* key)
{
    #define AES_256_ECB_KEY_SIZE     32
    #define AES_256_ECB_PACKET_SIZE  16

    NVIC_EnableIRQ(CRYPTO_IRQn);
    startCpuCycleCount = DWT->CYCCNT;

    srcPointerData[0] = (uint32_t)in;
    srcPointerData[1] = AES_256_ECB_PACKET_SIZE;
    srcPointerData[2] = 0;

    dstPointerData[0] = (uint32_t)out;
    dstPointerData[1] = AES_256_ECB_PACKET_SIZE;
    dstPointerData[2] = 0;

    CRYPTO->SRC_PTR       = (uint32_t)&srcPointerData[0];
    CRYPTO->DST_PTR       = (uint32_t)&dstPointerData[0];
    CRYPTO->OFFSET        = 0x00000000;
    CRYPTO->PRE_AAD_LEN   = 0x00000000;
    CRYPTO->POST_AAD_LEN  = 0x00000000;
    CRYPTO->PROC_LEN      = AES_256_ECB_PACKET_SIZE;
    CRYPTO->ICV_LEN       = 0x00000000;
    CRYPTO->ICV_OFFSET    = 0x00000000;
    CRYPTO->IV_OFFSET     = 0x00000000;
    CRYPTO->KEY_SZ        = 0x80000020;

    memcpy((volatile uint8_t*)CIPHER_CONTEXT->Data, key, AES_256_ECB_KEY_SIZE);

    CRYPTO->IRQ_EN   = 0x80000010;
    CRYPTO->IRQ_CTRL = (1UL << 24);

    if (enEncryptDecrypt == EN_CRYPTO_ENCRYPT)
        CRYPTO->CTRL = 0xe000e002;
    else
        CRYPTO->CTRL = 0xe0006002;
}

// =============================================================================================
void CB_CRYPTO_AES_256_CMAC_Encrypt(uint8_t* in, uint8_t length, uint8_t* out, uint8_t* key)
{
    #define AES_256_CMAC_KEY_SIZE     32
    #define AES_256_CMAC_ICV_SIZE     16

    NVIC_EnableIRQ(CRYPTO_IRQn);
    startCpuCycleCount = DWT->CYCCNT;

    srcPointerData[0] = (uint32_t)in;
    srcPointerData[1] = length;
    srcPointerData[2] = 0;

    dstPointerData[0] = (uint32_t)out;
    dstPointerData[1] = length;
    dstPointerData[2] = 0;

    CRYPTO->SRC_PTR       = (uint32_t)&srcPointerData[0];
    CRYPTO->DST_PTR       = (uint32_t)&dstPointerData[0];
    CRYPTO->OFFSET        = 0;
    CRYPTO->PRE_AAD_LEN   = length;
    CRYPTO->POST_AAD_LEN  = 0;
    CRYPTO->PROC_LEN      = length;
    CRYPTO->ICV_LEN       = AES_256_CMAC_ICV_SIZE;
    CRYPTO->ICV_OFFSET    = 0;
    CRYPTO->IV_OFFSET     = 0;
    CRYPTO->KEY_SZ        = AES_256_CMAC_KEY_SIZE;

    memcpy((uint8_t*)HASH_CONTEXT->Data, key, AES_256_CMAC_KEY_SIZE);

    CRYPTO->IRQ_EN   = 0x80000010;
    CRYPTO->IRQ_CTRL = (1UL << 24);
    CRYPTO->CTRL     = 0xc000c8f0;
}

// =============================================================================================
void CB_CRYPTO_AES_256_CCM(enEncryptDecrypt enEncryptDecrypt, const uint8_t *key, const uint8_t *nonce,
                           const uint8_t *adata, uint32_t adata_len,
                           const uint8_t *payload, uint32_t payload_len,
                           uint8_t *mic, uint8_t mic_len, uint8_t *outbuf)
{
    #define AES_256_CCM_KEY_SIZE      32
    #define AES_256_CCM_NONCE_SIZE    13
    #define IV_SIZE                  16
    #define ADATA_SIZE                2
    #define BO_SECTION_SIZE         16

    static uint8_t AES_256_CCM_KEY_AND_IV[48];
    static uint8_t AES_256_CCM_PACKET[256];
    static uint8_t IV[16];

    NVIC_EnableIRQ(CRYPTO_IRQn);
    startCpuCycleCount = DWT->CYCCNT;

    memset(AES_256_CCM_KEY_AND_IV, 0, sizeof(AES_256_CCM_KEY_AND_IV));
    memset(IV, 0, sizeof(IV));

    // Build IV
    IV[0] = 1;
    memcpy(&IV[1], nonce, AES_256_CCM_NONCE_SIZE);

    // Build KEY_AND_IV
    memcpy(&AES_256_CCM_KEY_AND_IV[0], key, 32);
    memcpy(&AES_256_CCM_KEY_AND_IV[32], IV, 16);

    // Build B0 block
    uint8_t B0Flag = 0x00;
    if (adata_len != 0) B0Flag |= 0x40;
    B0Flag |= ((mic_len - 2) / 2) << 3;
    B0Flag |= 1;
    AES_256_CCM_PACKET[0] = B0Flag;
    memcpy(&AES_256_CCM_PACKET[1], nonce, AES_256_CCM_NONCE_SIZE);
    AES_256_CCM_PACKET[14] = (uint8_t)(payload_len >> 8);
    AES_256_CCM_PACKET[15] = (uint8_t)(payload_len);

    // Build AAD
    uint32_t aDataTotalLength = 0;
    if (adata_len != 0) {
        AES_256_CCM_PACKET[BO_SECTION_SIZE]      = (uint8_t)(adata_len >> 8);
        AES_256_CCM_PACKET[BO_SECTION_SIZE + 1]  = (uint8_t)(adata_len);
        memcpy(&AES_256_CCM_PACKET[BO_SECTION_SIZE + ADATA_SIZE], adata, adata_len);
        uint8_t pad = (16 - ((ADATA_SIZE + adata_len) % 16)) % 16;
        for (uint8_t i = 0; i < pad; i++)
            AES_256_CCM_PACKET[BO_SECTION_SIZE + ADATA_SIZE + adata_len + i] = 0;
        aDataTotalLength = ADATA_SIZE + adata_len + pad;
    }

    uint32_t PRE_AAD_LEN_VALUE  = BO_SECTION_SIZE + aDataTotalLength;
    uint32_t POST_AAD_LEN_VALUE = BO_SECTION_SIZE + aDataTotalLength + payload_len;

    // Load payload
    memcpy(&AES_256_CCM_PACKET[BO_SECTION_SIZE + aDataTotalLength], payload, payload_len);

    // Append MIC for decrypt
    if (enEncryptDecrypt == EN_CRYPTO_DECRYPT) {
        memcpy(&AES_256_CCM_PACKET[BO_SECTION_SIZE + aDataTotalLength + payload_len], mic, mic_len);
    }

    // Set source/destination pointers
    srcPointerData[0] = (uint32_t)AES_256_CCM_PACKET;
    srcPointerData[1] = POST_AAD_LEN_VALUE + (enEncryptDecrypt == EN_CRYPTO_DECRYPT ? mic_len : 0);
    srcPointerData[2] = 0;

    dstPointerData[0] = (uint32_t)outbuf;
    dstPointerData[1] = (enEncryptDecrypt == EN_CRYPTO_DECRYPT) ? payload_len : POST_AAD_LEN_VALUE;
    dstPointerData[2] = 0;

    // Configure registers
    CRYPTO->SRC_PTR       = (uint32_t)&srcPointerData[0];
    CRYPTO->DST_PTR       = (uint32_t)&dstPointerData[0];
    CRYPTO->OFFSET        = 0;
    CRYPTO->PRE_AAD_LEN   = PRE_AAD_LEN_VALUE;
    CRYPTO->POST_AAD_LEN  = 0;
    CRYPTO->PROC_LEN      = POST_AAD_LEN_VALUE;
    CRYPTO->ICV_LEN       = mic_len;
    CRYPTO->ICV_OFFSET    = 0;
    CRYPTO->IV_OFFSET     = 0;
    CRYPTO->KEY_SZ        = 0x80000020;

    memcpy((uint8_t*)CIPHER_CONTEXT->Data, AES_256_CCM_KEY_AND_IV, 48);

    CRYPTO->IRQ_EN   = 0x80000010;
    CRYPTO->IRQ_CTRL = (1UL << 24);

    if (enEncryptDecrypt == EN_CRYPTO_ENCRYPT)
        CRYPTO->CTRL = 0xd400c032;
    else
        CRYPTO->CTRL = 0xd4004032;
}