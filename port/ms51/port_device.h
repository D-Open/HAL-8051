/**
 * @file    port_device.h
 * @brief   Single entry point to the MS51 16K register layer for port code.
 *
 * Port sources (port/common/ *.c and port/ms51/ *.c) include this file
 * instead of naming the device header directly, so that common port code
 * stays device independent.
 */
#ifndef PORT_DEVICE_H
#define PORT_DEVICE_H

#include "ms51_sfr.h"
#include "port_cfg.h"
#include "port_nu8051.h"

#define PORT_UID_HIRC16_TRIM    MS51_UID_HIRC16_TRIM

#endif /* PORT_DEVICE_H */
