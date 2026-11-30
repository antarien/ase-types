cmake_minimum_required(VERSION 3.20)

#[[
ASE FOUNDATION BUILD CONFIGURATION

@file        CMakeLists.txt
@brief       Build configuration for ase-types
@description Types library - Result, Option, error handling primitives.
             Header-only library for type-safe error handling.

@module      ase-types
@layer       0 (Foundation)
@usecase     usecase:100051 - resolve module dependencies
@created     2025-12-15
@modified    2026-10-16
@version     00.00.27.00027 [init]

Copyright (c) Jan Ohlmann. All rights reserved.
Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
SPDX-License-Identifier: LicenseRef-ASE-LIC

CMAKE MODULE COMPLIANCE

[ ] cmake_minimum_required(VERSION 3.20) as FIRST line
[ ] project() with VERSION and LANGUAGES CXX
[ ] message(STATUS) for configuration output
[ ] add_library() with INTERFACE for header-only
[ ] add_library(ase::{module} ALIAS ...) for namespace
[ ] target_include_directories() with INTERFACE and generator expressions
[ ] target_compile_features() with cxx_std_20
[ ] NO external dependencies (Layer 0)
[ ] include(GNUInstallDirs) for installation
[ ] install(DIRECTORY include/ ...) for headers
]]

# Parse local VERSION (SSOT) if not building from root
if(NOT DEFINED ASE_TYPES_VERSION)
    if(NOT EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/VERSION")
        message(FATAL_ERROR "VERSION file not found: ${CMAKE_CURRENT_SOURCE_DIR}/VERSION")
    endif()
    file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/VERSION" _VERSION_LINES)
    foreach(_LINE ${_VERSION_LINES})
        if(_LINE MATCHES "^ASE_TYPES=(.*)$")
            set(ASE_TYPES_VERSION "${CMAKE_MATCH_1}")
        endif()
    endforeach()
    if(NOT DEFINED ASE_TYPES_VERSION)
        message(FATAL_ERROR "ASE_TYPES version not found in VERSION file")
    endif()
endif()

project(ase-types VERSION ${ASE_TYPES_VERSION} LANGUAGES CXX)

# Generate version.hpp from template (SSOT)
configure_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/include/ase/types/version.hpp.in"
    "${CMAKE_CURRENT_BINARY_DIR}/include/ase/types/version.hpp"
    @ONLY
)

# ==============================================================================
# BUILD CONFIGURATION
# ==============================================================================



message(STATUS "Configuring ${PROJECT_NAME} v${PROJECT_VERSION}")

#[[
HEADER-ONLY LIBRARY
Type primitives: Result<T,E>, Option<T>, error codes.
]]
add_library(${PROJECT_NAME} INTERFACE
    #[[
    CORE
    Main types header and entry point.
    ]]
    include/ase/types/types.hpp

    #[[
    RESULT
    Result<T,E> type for error handling without exceptions.
    ]]
    include/ase/types/result.hpp

    #[[
    OPTION
    Option<T> type for optional values without std::optional.
    ]]
    include/ase/types/option.hpp

    #[[
    MESH WIRE
    Frozen World-Mesh wire contract: BIN_MSG band 92-106, RegionRect + chunk_in_region,
    ChunkSnapEntry/PlayerSnap/EntitySnap byte layouts, mesh intent PODs. Shared by all
    four tiers so no module restates a frame id (PLAN_ASE_COMPUTE_PHASE_00_CONTRACT WS-0.1).
    ]]
    include/ase/types/region_wire.hpp

    #[[
    TERRAIN DELTA WIRE
    The one byte layout of frame 106 (BIN_MSG_TERRAIN_DELTA): head, changed cells, offsets and
    sizes, plus the f16 bit form of the height field. Written by ase-terrain on the World,
    read by ase-replication on the Replica, so both ends read one layout (register F1304).
    ]]
    include/ase/types/terrain_delta_wire.hpp

    #[[
    CHUNK SNAPSHOT WIRE
    The one byte layout of ChunkSnapEntry (schema 2 with the rock surface) and of the SNAP_PAGE(96)
    framing that pages it: written by ase-terrain on the World, stored and paged by ase-replication,
    decoded by the receiving World. Cut out of region_wire.hpp by its reader set.
    ]]
    include/ase/types/chunk_snap_wire.hpp

    #[[
    HEXGRID WIRE
    Frozen planet hex-lattice seam: the ONE chunk-id packing in its two forms (3D
    chunk_coords_to_id at 20 bits per axis for the height stack, 2D cell_to_chunk_id at 32 bits
    per axis for the lattice plane, plus chunk_id_to_cell_x / chunk_id_to_cell_z), the
    int32-through-f32 hub bit-pattern codec, and the cell-interaction / project-spawn intent PODs.
    Shared by World, Replica and Engine so no module restates the packing
    (PLAN_ASE_LATTICE_PHASE_00_CONTRACT WS-K.2b, WS-K.4; 2D width amended 2026-08-04 by
    PLAN_ASE_PRESSURE_PHASE_01_ADDR).
    ]]
    include/ase/types/hexgrid_wire.hpp

    #[[
    GEOID QUERY
    Query PODs for geoid lookups, shared like the wire types above.
    ]]
    include/ase/types/geoid_query.hpp

    #[[
    RESIDENCY SEAM
    ResAlivRect - die modulübergreifende Tatsache, WELCHE Flächen dieses Knotens gerade
    bespielt sind. Erzeuger ist ase-geoid, Verbraucher sind die Familien-Sweeps; die Naht liegt
    aus demselben Grund in L0 wie types::RegionRect.

    SIE STAND BIS 2026-08-31 IN KEINER CMakeLists, obwohl DREI Module sie einbinden -
    modules/ase-geoid/src/cell/geoid_aliv_rect_sys.cpp,
    modules/ase-character/src/lifecycle/character_rest_sys.cpp und
    .../character_wake_sys.cpp. Gefunden hat es validate_cmake_files beim ersten Lauf der
    Batterie fuer foundation/ase-types SELBST: die Einheit liegt in keinem Tier-Zuschnitt, also
    hat dieses Tor sie nie gesehen. Vergessene Eintragung, keine tote Datei.
    ]]
    include/ase/types/residency.hpp
)
add_library(ase::types ALIAS ${PROJECT_NAME})

target_include_directories(${PROJECT_NAME}
    INTERFACE
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<BUILD_INTERFACE:${CMAKE_CURRENT_BINARY_DIR}/include>
        $<INSTALL_INTERFACE:include>
)

target_compile_features(${PROJECT_NAME} INTERFACE cxx_std_20)

#[[ VERBOTEN: No dependencies allowed in Layer 0! ]]

include(GNUInstallDirs)

install(TARGETS ${PROJECT_NAME}
    EXPORT ${PROJECT_NAME}-targets
)

install(DIRECTORY include/
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
)

if(ASE_BUILD_TESTS AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tests")
    add_subdirectory(tests)
endif()
