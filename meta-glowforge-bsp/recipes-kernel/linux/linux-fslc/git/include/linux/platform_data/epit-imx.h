/* SPDX-License-Identifier: GPL-2.0 */
/**
 * Low-level i.MX6 EPIT API.
 * Copyright (C) 2015-2018 Glowforge, Inc. <opensource@glowforge.com>
 *
 * The i.MX6 has two EPIT (Enhanced Periodic Interrupt Timer) units, both of
 * which are unused by the Linux kernel. This header exposes a low-level API
 * for configuring an EPIT.
 */

#ifndef __MACH_MXC_EPIT_H__
#define __MACH_MXC_EPIT_H__

#include <linux/types.h>

struct epit;
struct device_node;

typedef void (*epit_cb)(void *);

/**
 * epit_get() - returns a pointer to the EPIT for the given device_node
 * @np:		device tree node for EPIT1 or EPIT2
 *
 * Return: pointer to epit object, or NULL
 */
struct epit *epit_get(struct device_node *np);

/**
 * epit_init_freerunning() - initializes EPIT in "set and forget" mode
 * @epit:	pointer to epit object
 * @callback:	must be NULL: no interrupt handler is registered (the EPIT
 *		paces an SDMA script, which clears the status register)
 * @cb_arg:	unused
 *
 * The timer is started when epit_start() is called.
 *
 * Return: 0 on success, -EINVAL for a non-NULL callback
 */
int epit_init_freerunning(struct epit *epit, epit_cb callback, void *cb_arg);

/**
 * epit_hz_to_divisor() - converts frequency in hertz to a clock divider value
 * @epit:	pointer to epit object
 * @hz:		frequency in Hz
 *
 * Return: divisor value for the desired frequency
 */
u32 epit_hz_to_divisor(struct epit *epit, u32 hz);

/**
 * epit_start() - starts an EPIT with the given period
 * @epit:	pointer to epit object
 * @divisor:	length of timer interval in ticks
 */
void epit_start(struct epit *epit, u32 divisor);

/**
 * epit_start_hz() - starts a free-running EPIT with the given frequency
 * @epit:	pointer to epit object
 * @hz:		frequency in Hz
 */
void epit_start_hz(struct epit *epit, u32 hz);

/**
 * epit_stop() - stops an EPIT
 * @epit:	pointer to epit object
 */
void epit_stop(struct epit *epit);

/**
 * epit_set_divisor() - change an EPIT's period
 * @epit:	pointer to epit object
 * @divisor:	new length of timer interval in ticks
 *
 * Takes effect the next time epit_start() is called.
 */
void epit_set_divisor(struct epit *epit, u32 divisor);

/**
 * epit_set_hz() - change an EPIT's frequency
 * @epit:	pointer to epit object
 * @hz:		new frequency in Hz
 *
 * Takes effect the next time epit_start() is called.
 */
void epit_set_hz(struct epit *epit, u32 hz);

/**
 * epit_sdma_event() - returns the EPIT's SDMA event number
 * @epit:	pointer to epit object
 *
 * Return: the EPIT's SDMA event number, or -1 when its device tree node
 * names none
 */
int epit_sdma_event(struct epit *epit);

/**
 * epit_status_register_address() - returns physical address of status register
 * @epit:	pointer to epit object
 *
 * Return: the physical address of the EPIT's EPITSR register
 */
u32 epit_status_register_address(struct epit *epit);

#endif
