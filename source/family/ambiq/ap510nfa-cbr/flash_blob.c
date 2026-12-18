/* Flash algorithm for Apollo510
 *
 * DAPLink Interface Firmware
 * Copyright (c) 2009-2026 Arm Limited, All Rights Reserved
 * SPDX-License-Identifier: Apache-2.0
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

// Generated from 'Apollo510.FLM' (Apollo510)
// digest = 7aa13294e673deb8d66536248a9213f56b05abd8eda7b48249d111d8257e4b3f,
// file size = 10552 algo version = 0x101, algo size = 352 (0x160)
static const uint32_t Apollo510_flash_prog_blob[] = {
    0xe7fdbe00, 0x47702000, 0x47702000, 0x0008f244, 0xf2c421c3, 0x60010001,
    0x61c12100, 0x47706001, 0xb082b510, 0x0004f240, 0x2e7cf44f, 0x0000f2c0,
    0x44482100, 0x32fff04f, 0xc020f8d0, 0x3021f244, 0x2034f2c1, 0x4380f44f,
    0xe000f8cd, 0x47e02400, 0x0108f244, 0xf2c422c3, 0x28000101, 0x61cc600a,
    0x900fea5f, 0xb002600c, 0xbf00bd10, 0xb082b510, 0xf5a02400, 0xebb40080,
    0x94015f90, 0x2001bf1e, 0xbd10b002, 0x0104f240, 0xf2c00b42, 0xf2440100,
    0x44493021, 0x2100684b, 0x2034f2c1, 0xf2444798, 0x22c30108, 0x0101f2c4,
    0x600a2800, 0x600c61cc, 0x900fea5f, 0xbd10b002, 0x0f82f5b0, 0x0c01f04f,
    0xea41d32a, 0xf0130300, 0xd1250303, 0xb082b580, 0x0304f240, 0x0080f5a0,
    0x0300f2c0, 0xf8d3444b, 0x0883c020, 0x3021f244, 0x0e91ea4f, 0xf2c12101,
    0xf8cd2034, 0x47e0e000, 0x0108f244, 0xf2c422c3, 0x28000101, 0xf04f600a,
    0xea5f0200, 0x61ca9c0f, 0xb002600a, 0x4080e8bd, 0x47704660, 0x00000000,
    0x0200ff01, 0x0200ff05, 0x0200ff09, 0x0200ff0d, 0xdeadbeef, 0xdeadbeef,
    0xdeadbeef, 0xdeadbeef, 0x0200ff21, 0x0200ff29, 0x0200ff2d, 0x0200ff35,
    0xdeadbeef, 0x0200ff4d, 0x0200ff51, 0xdeadbeef};

// Start address of flash
static const uint32_t flash_start = 0x00410000;
// Size of flash
static const uint32_t flash_size = 0x003f0000;

/**
 * List of start and size for each size of flash sector - even indexes are
 * start, odd are size The size will apply to all sectors between the listed
 * address and the next address in the list. The last pair in the list will have
 * sectors starting at that address and ending at address flash_start +
 * flash_size.
 */
static const sector_info_t sectors_info[] = {
    {0x00410000, 0x00002000},
};

static const program_target_t flash = {
    0x20000005, // Init
    0x20000009, // UnInit
    0x20000021, // EraseChip
    0x2000006d, // EraseSector
    0x200000b9, // ProgramPage
    0x00000000, // Verify

    // BKPT : start of blob + 1
    // RSB  : blob start + header + rw data offset
    // RSP  : stack pointer
    {
        0x20000001,
        0x2000011c,
        0x20002000
    },

    // mem buffer location
    0x20002000,
    // location to write prog_blob in target RAM
    0x20000000,
    // prog_blob size
    sizeof(Apollo510_flash_prog_blob),
    // address of prog_blob
    Apollo510_flash_prog_blob,
    // ram_to_flash_bytes_to_be_written
    0x00002000,
};
