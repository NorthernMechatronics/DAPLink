/**
 * @file    target_reset.c
 * @brief   Target reset for the new target
 *
 * DAPLink Interface Firmware
 * Copyright (c) 2009-2016, ARM Limited, All Rights Reserved
 * SPDX-License-Identifier: Apache-2.0
 *
 * Licensed under the Apache License, Version 2.0 (the "License"); you may
 * not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 * http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS, WITHOUT
 * WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */
#include <stdint.h>

#include "util.h"
#include "cmsis_os2.h"
#include "target_config.h"
#include "swd_host.h"
#include "debug_cm.h"
#include "DAP_config.h"
#include "DAP.h"
#include "target_family.h"
#include "device.h"
#include "daplink_debug.h"

#define AIRCR_ADDR  (0xE000ED0C)
#define DHCSR_ADDR  (0xE000EDF0)
#define DEMCR_ADDR  (0xE000EDFC)
#define MCUCTRL_SCRATCH0_510_ADDR  (0x400201B8) // Replace with actual address
#define MCUCTRL_BOOTLDR_510_ADDR   (0x400201C0) // Replace with actual address
#define JDEC_PID_ADDR           (0xE00FEFE0) // Replace with actual address

static void ap510_target_reset(void)
{
    swd_set_target_reset(1);
    osDelay(2);
    swd_set_target_reset(0);
    osDelay(2);
}

static uint32_t ap510_target_halt(void)
{
    uint32_t val;

    // Wait until core is halted
    do {
        if (!swd_read_word(DHCSR_ADDR, &val)) {
            return 0;
        }
    } while ((val & S_HALT) == 0);

    return 1;
}

uint8_t swd_set_target_state_ap510(target_state_t state)
{
    uint32_t val, val1, scratch0, nonsecure, tmpreg, jdecpid, bootldr, demcr, timeout;
    int8_t ap_retries = 2;
    int8_t done = 0;

    timeout = 0;
    nonsecure = 1;

    swd_init();
    switch (state) {
        case RESET_HOLD:
            swd_set_target_reset(1);
            break;

        case RESET_RUN:
            ap510_target_reset();
            swd_off();
            break;

        case RESET_PROGRAM:
            if (!swd_init_debug()) {
                return 0;
            }

            // Enable debug and halt the core (DHCSR <- 0xA05F0003)
            while (swd_write_word(DHCSR_ADDR, DBGKEY | C_DEBUGEN | C_HALT) == 0) {
                if (--ap_retries <= 0) {
                    return 0;
                }
                // Target is in invalid state?
                ap510_target_reset();
            }

            // Wait until core is halted
            if (!ap510_target_halt()) {
                return 0;
            }

            //
            // Read the Peripheral ID.
            // JEDEC PN = (PID1[[3:0] << 8) | PID0[7:0] (ignore [3:0])
            //
            if (!swd_read_word(JDEC_PID_ADDR, &tmpreg)) {
                return 0;
            }

            if (!swd_read_word(JDEC_PID_ADDR + 4, &jdecpid)) {
                return 0;
            }
            
            // Confirm it is an Apollo510
            // Apollo510: 0xEA0
            // Apollo510L: 0xE90
            tmpreg &= 0xF0;
            jdecpid &= 0x0F;
            jdecpid <<= 8;
            jdecpid |= tmpreg;

            if (jdecpid == 0xEA0) {
                if (!swd_read_word(MCUCTRL_BOOTLDR_510_ADDR, &bootldr)) {
                    return 0;
                }

                if ((bootldr & 0x0C000000) == 0x04000000) {
                    nonsecure = 0;
                }
            }
            else {
                return 0;
            }

            if (nonsecure == 0) {
                //
                // Set MCUCTRL Scratch0, indicating that the Bootloader needs to run, then halt when it is finished.
                //
                if (!swd_read_word(MCUCTRL_SCRATCH0_510_ADDR, &scratch0)) {
                    return 0;
                }

                if (!swd_write_word(MCUCTRL_SCRATCH0_510_ADDR, scratch0 | 0x01)) {
                    return 0;
                }
            }
            else {
                //
                // Set VC_CORERESET in the DEMCR.
                //
                if (!swd_read_word(DEMCR_ADDR, &demcr)) {
                    return 0;
                }

                if (!swd_write_word(DEMCR_ADDR, demcr | 0x01)) {
                    return 0;
                }
            }

            if (!swd_write_word(AIRCR_ADDR, 0x05FA0004)) {
                return 0;
            }
            osDelay(35);

            ap_retries = 0;
            do {
                if (!swd_read_word(DHCSR_ADDR, &val)) {
                    return 0;
                }
                ap_retries++;

                if ( (val == 0xFFFFFFFF) || (val & 0xFFFF0000) == 0x05FA0000) {

                    if (!swd_read_word(DHCSR_ADDR, &val1)) {
                        return 0;
                    }

                    if (((val1 & 0x01000000) == 0) && ((val & ~0x01000000) == val1)) {
                        done = 1;
                    }
                }

                if ((ap_retries >= 10) && (done != 1)) {
                    done = 1;
                    timeout = 1;
                }
                osDelay(10);
            } while (done == 0);

            if (nonsecure == 1) {
                if (!swd_read_word(DEMCR_ADDR, &demcr)) {
                    return 0;
                }

                if (!swd_write_word(DEMCR_ADDR, demcr & 0x01)) {
                    return 0;
                }
            }

            if (timeout == 1) {
                return 0;
            }

            break;

        case NO_DEBUG:
            if (!swd_write_word(DHCSR_ADDR, DBGKEY)) {
                return 0;
            }

            break;

        case DEBUG:
            if (!JTAG2SWD()) {
                return 0;
            }

            if (!swd_write_dp(DP_ABORT, STKCMPCLR | STKERRCLR | WDERRCLR | ORUNERRCLR)) {
                return 0;
            }

            // Ensure CTRL/STAT register selected in DPBANKSEL
            if (!swd_write_dp(DP_SELECT, 0)) {
                return 0;
            }

            // Power up
            if (!swd_write_dp(DP_CTRL_STAT, CSYSPWRUPREQ | CDBGPWRUPREQ)) {
                return 0;
            }

            // Enable debug
            if (!swd_write_word(DHCSR_ADDR, DBGKEY | C_DEBUGEN)) {
                return 0;
            }
            break;

        case HALT:
            if (!swd_init_debug()) {
                return 0;
            }

            if (!swd_write_word(DHCSR_ADDR, DBGKEY | C_DEBUGEN | C_HALT)) {
                return 0;
            }

            if (!ap510_target_halt()) {
                return 0;
            }
            break;

        case RUN:
            if (!swd_write_word(DHCSR_ADDR, DBGKEY)) {
                return 0;
            }
            swd_off();
            break;

        default:
            return 0;
    }

    return 1;
}

const target_family_descriptor_t g_ambiq_ap510 = {
    .family_id = kAmbiq_ap510_FamilyID,
    .default_reset_type = kSoftwareReset,
    .soft_reset_type = SYSRESETREQ,
    .target_set_state = swd_set_target_state_ap510,
};
