/**
 * @file    port_device.h
 * @brief   Single entry point to the N76E003 register layer for port code.
 *
 * Port sources (port/common/ *.c and port/n76e003/ *.c) include this file
 * instead of naming the device header directly, so that common port code
 * stays device independent.
 */
#ifndef PORT_DEVICE_H
#define PORT_DEVICE_H

#include "n76e003_sfr.h"
#include "port_cfg.h"
#include "port_nu8051.h"

#define PORT_UID_HIRC16_TRIM    N76E003_UID_HIRC16_TRIM

#endif /* PORT_DEVICE_H */
