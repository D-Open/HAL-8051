/**
 * @file    port_device.h  (host fake)
 * @brief   Replaces port/<device>/port_device.h in host tests so that the
 *          REAL port sources (port/common/port_gpio.c) run on the PC
 *          against simulated SFRs (fake_sfr.h).
 *
 * Found before the device version because tests/host/fake comes first in
 * the include path (tests/host/Makefile).
 */
#ifndef PORT_DEVICE_H
#define PORT_DEVICE_H

#include "fake_sfr.h"
#include "port_cfg.h"
#include "port_nu8051.h"

#endif /* PORT_DEVICE_H */
