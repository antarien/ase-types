#pragma once

/**
 * ASE MODULE TYPES (SSOT)
 *
 * @file        chunk_snap_wire.hpp
 * @design      DSGN_021
 * @brief       The one byte layout of ChunkSnapEntry and of the SNAP_PAGE(96) framing that pages it
 * @description A ChunkSnapEntry is the full-fidelity terrain slice of one chunk. The World writes it
 *              (ase-terrain, trn_snap_write_entry), the Replica stores, persists and pages it
 *              (ase-replication, ReplicaRgnChnkResourceManager, ReplicaHoffSeedSystem), and the
 *              receiving World decodes it (TerrainChunkLayerResourceManager::hold_snap_entry). Two
 *              processes, no shared Hub - the reason this layout lives in Layer 0 (geoid_query.hpp).
 *
 *              WHY A HEADER OF ITS OWN. The layout stood in region_wire.hpp, which 770 own units of
 *              the avt build see. A change of the chunk slice then compiled every one of them again,
 *              although only the writer, the pager and the decoder read it. Its readers include this
 *              header directly; the frame id BIN_MSG_WORLD_SNAP_PAGE stays with the other frame ids
 *              in region_wire.hpp.
 *
 *              WHAT THIS HEADER MAY CARRY. The frame layout - entry head, grids, page head, offsets,
 *              sizes, the schema number - and the f16 marker of a rock cell nobody holds. No scale and
 *              no code of a row kind: those are {MODULE}_CONST_* values of hub_constants.json.
 *
 *              SCHEMA 2 (PLAN_ASE_VIVARIUM_PHASE_11_TERR T.15 point 7) appends the rock surface
 *              below the earth, one f16 per macro node like the heights. A writer that holds no
 *              rock writes CHUNK_SNAP_ROCK_NONE in every cell: the Replica builds its entries from
 *              cell deltas, which carry no rock, so its entries say "no rock", and the reader then
 *              derives the rock of the chunk instead of laying a false one. A reader of schema 2
 *              refuses a page of schema 1 whole (TerrainDltSnapRcvSystem, ReplicaCtchSchmSystem).
 *
 *              LAYOUT OF ONE ENTRY (little endian, offsets in bytes):
 *                [0]    schema_ver u16 = SNAP_ENTRY_SCHEMA_VER
 *                [2]    chunk_x i32, [6] chunk_z i32 - the absolute chunk address
 *                [10]   version u64 - the chunk state version
 *                [18]   heights, 1024 cells of f16
 *                [2066] materials, 1024 cells of u8
 *                [3090] moisture, 1024 cells of u8
 *                [4114] fertility, 1024 cells of u8
 *                [5138] rock surface, 1024 cells of f16, CHUNK_SNAP_ROCK_NONE where none is held
 *
 *              Import via:
 *                #include <ase/types/chunk_snap_wire.hpp>
 *                using ase::types::CHUNK_SNAP_ENTRY_SZ;
 *
 * @module      ase-types
 * @layer       0 (Foundation)
 * @category    network/message
 * @usecase     usecase:100023 - replicate world state
 * @actor       World State Replicator (WORLSTAREP)
 * @created     2026-11-30
 * @modified    2026-11-30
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
 * [ ] Abbreviations documented (SNAP snapshot, HDR head, OFF offset, SZ size, VER version)
 * [ ] Wire layouts stated as offsets/sizes, not sizeof() of padded structs
 */

#include <cstdint>

namespace ase::types {

// ChunkSnapEntry - the full-fidelity per-chunk terrain slice (SNAP_PAGE payload).
// Header 18 B, then five fixed grids; 7186 B per chunk in total. The SAME schema
// serves the chunk persistence path, so there is exactly one encoder.
constexpr uint16_t SNAP_ENTRY_SCHEMA_VER      = 2u;       // bumped only by a contract change, never silently
constexpr uint32_t CHUNK_SNAP_HDR_SZ          = 18u;      // schema_ver(2) + cx(4) + cz(4) + version(8)
constexpr uint32_t CHUNK_SNAP_OFF_SCHEMA_VER  = 0u;       // u16 offset of the schema version
constexpr uint32_t CHUNK_SNAP_OFF_CX          = 2u;       // i32 offset of the chunk X
constexpr uint32_t CHUNK_SNAP_OFF_CZ          = 6u;       // i32 offset of the chunk Z
constexpr uint32_t CHUNK_SNAP_OFF_VERSION     = 10u;      // u64 offset of the chunk state version
constexpr uint32_t CHUNK_SNAP_CELLS           = 1024u;    // 32*32 cells per chunk grid
constexpr uint32_t CHUNK_SNAP_HEIGHTS_SZ      = 2048u;    // heights: 1024 cells * f16
constexpr uint32_t CHUNK_SNAP_MATERIALS_SZ    = 1024u;    // materials: 1024 cells * u8
constexpr uint32_t CHUNK_SNAP_MOISTURE_SZ     = 1024u;    // moisture: 1024 cells * u8
constexpr uint32_t CHUNK_SNAP_FERTILITY_SZ    = 1024u;    // fertility: 1024 cells * u8
constexpr uint32_t CHUNK_SNAP_ROCK_SZ         = 2048u;    // rock surface: 1024 cells * f16 (schema 2)
constexpr uint32_t CHUNK_SNAP_OFF_HEIGHTS     = 18u;      // grid offsets follow the 18 B header in order
constexpr uint32_t CHUNK_SNAP_OFF_MATERIALS   = 2066u;    // 18 + 2048
constexpr uint32_t CHUNK_SNAP_OFF_MOISTURE    = 3090u;    // 2066 + 1024
constexpr uint32_t CHUNK_SNAP_OFF_FERTILITY   = 4114u;    // 3090 + 1024
constexpr uint32_t CHUNK_SNAP_OFF_ROCK        = 5138u;    // 4114 + 1024
constexpr uint16_t CHUNK_SNAP_ROCK_NONE       = 0x7E00u;  // f16 quiet NaN: the writer holds no rock for this cell
constexpr uint32_t CHUNK_SNAP_ENTRY_SZ        = 7186u;    // 18 + 2048 + 3*1024 + 2048 - one chunk on the wire

// SNAP_PAGE(96) framing - lane-fit paging of the baseline transfer.
// 8 entries * 7186 + 23 B header = 57511 B < 60000 < the 65536 lane buffer.
constexpr uint32_t SNAP_PAGE_MAX_BYTES     = 60000u;  // hard page ceiling kept below the lane buffer
constexpr uint32_t SNAP_PAGE_HDR_SZ        = 23u;     // id(1) + handoff_id(8) + region_id(4) + page_idx(4) + page_total(4) + entry_count(2)
constexpr uint32_t SNAP_PAGE_MAX_ENTRIES   = 8u;      // chunks per page at CHUNK_SNAP_ENTRY_SZ
constexpr uint32_t SNAP_PAGE_OFF_HANDOFF   = 1u;      // u64 offset of the handoff id
constexpr uint32_t SNAP_PAGE_OFF_REGION    = 9u;      // u32 offset of the region id
constexpr uint32_t SNAP_PAGE_OFF_PAGE_IDX  = 13u;     // u32 offset of this page's index
constexpr uint32_t SNAP_PAGE_OFF_PAGE_TOT  = 17u;     // u32 offset of the total page count
constexpr uint32_t SNAP_PAGE_OFF_ENTRY_CNT = 21u;     // u16 offset of the entry count in this page

static_assert(CHUNK_SNAP_OFF_ROCK + CHUNK_SNAP_ROCK_SZ == CHUNK_SNAP_ENTRY_SZ,
              "the rock grid is the last grid of ChunkSnapEntry: the entry ends where it ends");
static_assert(SNAP_PAGE_HDR_SZ + SNAP_PAGE_MAX_ENTRIES * CHUNK_SNAP_ENTRY_SZ <= SNAP_PAGE_MAX_BYTES,
              "a full SNAP_PAGE must fit below its page ceiling");

}  // namespace ase::types
