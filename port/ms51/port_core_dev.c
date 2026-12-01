/**
 * @file    port_core_dev.c
 * @brief   MS51 16K-specific part of the Core port: HIRC trimming.
 *
 * The MS51 HIRC is factory trimmed for both 16 MHz and 24 MHz (datasheet
 * 8.3.1). Both trims are stored in the UID area and are read with IAP
 * READ_UID:
 *     16 MHz : offset 0x30 (RCTRIM0), 0x31 (RCTRIM1)
 *     24 MHz : offset 0x38 (RCTRIM0), 0x39 (RCTRIM1)
 * The register-level procedure (offsets, -14 steps for 16.6 MHz) is not in
 * the MS51 datasheet; it was cross-checked with the vendor reference code.
 * TODO: confirm against the MS51 16K Technical Reference Manual.
 *
 * Same 9-bit trim format as the N76E003: RCTRIM0[7:0] = TRIM[8:1],
 * RCTRIM1[0] = TRIM[0]; both TA protected, reloaded by power-on only.
 */
#include "port_device.h"

#define HIRC_16M6_STEPS_MS51      14u

hal_status_t port_core_dev_hirc_trim(uint8_t src)
{
    uint8_t  t0;
    uint8_t  t1;
    uint8_t  base;
    uint16_t trim;

    base = (src == (uint8_t)HAL_CORE_CLK_HIRC_24M) ? MS51_UID_HIRC24_TRIM
                                                   : MS51_UID_HIRC16_TRIM;

    t0 = port_iap_read_byte(IAPCN_CMD_READ_UID, base);
    t1 = port_iap_read_byte(IAPCN_CMD_READ_UID, (uint16_t)base + 1u);
    if ((t0 == 0xFFu) && (t1 == 0xFFu))
    {
        return HAL_ERROR;                   /* factory data not present    */
    }

    if (src == (uint8_t)HAL_CORE_CLK_HIRC_16M6)
    {
        trim = ((uint16_t)t0 << 1) | (uint16_t)(t1 & 0x01u);
        trim = (trim > HIRC_16M6_STEPS_MS51)
             ? (uint16_t)(trim - HIRC_16M6_STEPS_MS51) : 0u;
        t0 = (uint8_t)(trim >> 1);
        t1 = (uint8_t)(trim & 0x01u);
    }

    PORT_TA_WRITE(RCTRIM0, t0);
    PORT_TA_WRITE(RCTRIM1, t1);
    return HAL_OK;
}
