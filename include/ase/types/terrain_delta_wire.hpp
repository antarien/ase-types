#pragma once

/**
 * ASE MODULE TYPES (SSOT)
 *
 * @file        terrain_delta_wire.hpp
 * @design      DSGN_021
 * @brief       The one byte layout of frame 106 (BIN_MSG_TERRAIN_DELTA) and the f16 form of its height field
 * @description Frame 106 crosses a real TIER boundary: the World writes it (ase-terrain,
 *              TerrainDltPubSystem over trn_dlt_encode_frame) and the Replica reads it
 *              (ase-replication, ReplicaCellRcvSystem). Two processes, two registries, no shared
 *              Hub - which is exactly what Layer 0 exists for (the reasoning of geoid_query.hpp).
 *
 *              ONE LAYOUT FOR BOTH ENDS. A frame layout held by each end on its own drifts apart
 *              without any gate seeing it, and the reader then refuses every frame on its length
 *              check. The layout lives here once; the writer and the reader both read it.
 *
 *              WHAT THIS HEADER MAY CARRY. The frame layout - head, cells, offsets, sizes - and
 *              the f16 bit form the Replica stores the height field in. No scale, no quantisation
 *              factor and no other constant of a row kind: those are {MODULE}_CONST_* values of
 *              hub_constants.json or stay in their module. The layer byte of a cell is the hub
 *              constant TER_CONST_LYR_ID_* the World reads, never a number of this header.
 *
 *              LAYOUT (little endian, offsets in bytes):
 *                [0]  id u8 = BIN_MSG_TERRAIN_DELTA (region_wire.hpp)
 *                [1]  region_id u32 - the routing region of the chunk
 *                [5]  chunk_x i32, [9] chunk_z i32 - the absolute chunk address
 *                [13] version u32 - low half of the u64 chunk version, a real integer, never f32
 *                [17] cell_count u16
 *                [19] cell_count cells of { cell_idx u16, layer u8, value f32 }
 *
 *              Import via:
 *                #include <ase/types/terrain_delta_wire.hpp>
 *                using ase::types::TRN_DLT_HDR_SZ;
 *
 * @module      ase-types
 * @layer       0 (Foundation)
 * @category    network/message
 * @usecase     usecase:100023 - replicate world state
 * @actor       World State Replicator (WORLSTAREP)
 * @created     2026-11-29
 * @modified    2026-11-29
 * @version     00.00.29.00029 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 *
 * ECS TYPES COMPLIANCE
 *
 * [ ] All constants defined (no magic numbers in code)
 * [ ] Every constant has inline comment (English, explains purpose)
 * [ ] NO enum class (only constexpr uint8_t for enumeration values)
 * [ ] Type aliases defined - N/A, the layout is offsets and sizes
 * [ ] InvalidEntityId = UINT32_MAX defined (if needed) - N/A, no entity reference travels here
 * [ ] Abbreviations documented (TRN terrain, DLT delta, HDR head, OFF offset, SZ size)
 * [ ] Wire layouts stated as offsets/sizes, not sizeof() of padded structs
 */

#include <cstdint>
#include <cstring>

namespace ase::types {

/**
 * FRAME 106 HEAD
 * id(1) + region_id(4) + chunk_x(4) + chunk_z(4) + version(4) + cell_count(2).
 */
constexpr uint32_t TRN_DLT_HDR_SZ = 19;          // bytes of the head; the first cell starts here
constexpr uint32_t TRN_DLT_OFF_REGION = 1;       // u32 offset of the routing region_id
constexpr uint32_t TRN_DLT_OFF_CHUNK_X = 5;      // i32 offset of the absolute chunk X
constexpr uint32_t TRN_DLT_OFF_CHUNK_Z = 9;      // i32 offset of the absolute chunk Z
constexpr uint32_t TRN_DLT_OFF_VERSION = 13;     // u32 offset of the chunk version (to_ver low half)
constexpr uint32_t TRN_DLT_OFF_CELL_COUNT = 17;  // u16 offset of the changed-cell count

/**
 * FRAME 106 CELL
 * cell_idx(2) + layer(1) + value f32(4). A height travels as the f32 the World computed, a
 * material or moisture class as its u8 widened to f32; the Replica narrows each to its grid.
 */
constexpr uint32_t TRN_DLT_CELL_SZ = 7;          // bytes of one changed-cell entry
constexpr uint32_t TRN_DLT_CELL_OFF_LAYER = 2;   // u8 offset of the layer byte inside a cell
constexpr uint32_t TRN_DLT_CELL_OFF_VALUE = 3;   // f32 offset of the value inside a cell
constexpr uint32_t TRN_DLT_CELLS_MAX = 3072;     // 3 macro layers * 1024 cells (the full-chunk worst case)
constexpr uint32_t TRN_DLT_FRAME_MAX =
    TRN_DLT_HDR_SZ + TRN_DLT_CELLS_MAX * TRN_DLT_CELL_SZ;  // 21523 B < the 65536 B lane buffer

/**
 * @brief Convert an IEEE 754 binary32 to binary16 bits (round-to-nearest-even)
 *
 * The ChunkSnapEntry heights grid is f16 (region_wire.hpp: CHUNK_SNAP_HEIGHTS_SZ = 1024 * 2 B):
 * the World writes its snapshot pages with it and the Replica narrows a frame-106 height into
 * its cached grid with it, so both ends hold one bit form. ase-math carries no f16 helper;
 * overflow saturates to infinity, NaN keeps a payload bit, subnormals go through the standard
 * re-bias shift.
 */
inline uint16_t trn_f32_to_f16_bits(float value) {
    uint32_t bits = 0;
    std::memcpy(&bits, &value, 4);
    uint32_t sign = (bits >> 16) & 0x8000u;
    uint32_t exp = (bits >> 23) & 0xFFu;
    uint32_t mant = bits & 0x7FFFFFu;
    if (exp == 0xFFu) {
        // Inf / NaN: keep NaN-ness by forcing a mantissa bit when any payload existed
        uint32_t nan_bit = (mant != 0u) ? 0x200u : 0u;
        return static_cast<uint16_t>(sign | 0x7C00u | nan_bit);
    }
    int32_t new_exp = static_cast<int32_t>(exp) - 127 + 15;
    if (new_exp >= 0x1F) {
        return static_cast<uint16_t>(sign | 0x7C00u);  // overflow → signed infinity
    }
    if (new_exp <= 0) {
        if (new_exp < -10) {
            return static_cast<uint16_t>(sign);  // underflow → signed zero
        }
        // Subnormal half: shift the implicit-1 mantissa into range, round to nearest even
        mant |= 0x800000u;
        uint32_t shift = static_cast<uint32_t>(14 - new_exp);
        uint32_t half_mant = mant >> shift;
        uint32_t rem = mant & ((1u << shift) - 1u);
        uint32_t halfway = 1u << (shift - 1u);
        if (rem > halfway || (rem == halfway && (half_mant & 1u) != 0u)) {
            ++half_mant;
        }
        return static_cast<uint16_t>(sign | half_mant);
    }
    // Normal half: round the 13 dropped mantissa bits to nearest even
    uint32_t half_mant = mant >> 13;
    uint32_t rem = mant & 0x1FFFu;
    if (rem > 0x1000u || (rem == 0x1000u && (half_mant & 1u) != 0u)) {
        ++half_mant;
        if (half_mant == 0x400u) {  // mantissa carry ripples into the exponent
            half_mant = 0;
            ++new_exp;
            if (new_exp >= 0x1F) {
                return static_cast<uint16_t>(sign | 0x7C00u);
            }
        }
    }
    return static_cast<uint16_t>(sign | (static_cast<uint32_t>(new_exp) << 10) | half_mant);
}

}  // namespace ase::types
