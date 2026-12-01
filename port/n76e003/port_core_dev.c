/**
 * @file    port_core_dev.c
 * @brief   N76E003-specific part of the Core port: HIRC trimming.
 *
 * HIRC trim (datasheet 13.5):
 *   - 9-bit value HIRCTRIM[8:0] = RCTRIM0[7:0] : RCTRIM1[0]
 *   - one step ~ 0.25 % (~40 kHz); decreasing the value raises the frequency
 *   - "decrease reset value 15 (dec.) will trim HIRC to 16.6 MHz"
 *   - RCTRIM0/1 are reloaded only by power-on reset and are TA protected.
 *
 * The datasheet example derives 16.6 MHz from the *current* RCTRIM value and
 * relies on POF, which is not idempotent across warm resets and consumes the
 * POF reset-cause flag. This port instead always starts from the factory
 * 16 MHz value stored in the UID area (IAP READ_UID @ 0x30/0x31), so any
 * sequence of calls and resets yields the same frequency.
 */
#include "port_device.h"

#define HIRC_16M6_STEPS_N76E003   15u   /* datasheet 13.5                 */
#define HIRC_16M6_STEPS_N76S003   16u   /* vendor reference for N76S003   */

hal_status_t port_core_dev_hirc_trim(uint8_t src)
{
    uint8_t  t0;
    uint8_t  t1;
    uint16_t trim;
    uint16_t did;
    uint8_t  steps;

    if (src == (uint8_t)HAL_CORE_CLK_HIRC_24M)
    {
        return HAL_UNSUPPORTED;
    }

    t0 = port_iap_read_byte(IAPCN_CMD_READ_UID, PORT_UID_HIRC16_TRIM);
    t1 = port_iap_read_byte(IAPCN_CMD_READ_UID, PORT_UID_HIRC16_TRIM + 1u);
    if ((t0 == 0xFFu) && (t1 == 0xFFu))
    {
        return HAL_ERROR;                   /* factory data not present    */
    }

    if (src == (uint8_t)HAL_CORE_CLK_HIRC_16M6)
    {
        did  = port_iap_read_byte(IAPCN_CMD_READ_DID, 0x0000u);
        did |= (uint16_t)port_iap_read_byte(IAPCN_CMD_READ_DID, 0x0001u) << 8;
        steps = (did == N76S003_DID) ? HIRC_16M6_STEPS_N76S003
                                     : HIRC_16M6_STEPS_N76E003;

        trim = ((uint16_t)t0 << 1) | (uint16_t)(t1 & 0x01u);
        trim = (trim > steps) ? (uint16_t)(trim - steps) : 0u;
        t0 = (uint8_t)(trim >> 1);
        t1 = (uint8_t)(trim & 0x01u);
    }

    PORT_TA_WRITE(RCTRIM0, t0);
    PORT_TA_WRITE(RCTRIM1, t1);
    return HAL_OK;
}
