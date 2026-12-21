# ad9361
no_os_sources_ifdef(CONFIG_RF_TRANSCEIVER_AD9361
    ${CMAKE_CURRENT_SOURCE_DIR}/ad9361/ad9361.c
    ${CMAKE_CURRENT_SOURCE_DIR}/ad9361/ad9361_api.c
    ${CMAKE_CURRENT_SOURCE_DIR}/ad9361/ad9361_conv.c
    ${CMAKE_CURRENT_SOURCE_DIR}/ad9361/ad9361_ext_band_ctrl.c
    ${CMAKE_CURRENT_SOURCE_DIR}/ad9361/ad9361_util.c)
no_os_sources_ifdef(CONFIG_RF_TRANSCEIVER_IIO_AD9361 ${CMAKE_CURRENT_SOURCE_DIR}/ad9361/iio_ad9361.c)
target_include_directories(no-os PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/ad9361)

# adf7023
no_os_sources_ifdef(CONFIG_RF_TRANSCEIVER_ADF7023 ${CMAKE_CURRENT_SOURCE_DIR}/adf7023/adf7023.c)
target_include_directories(no-os PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/adf7023)

# hmc630x
no_os_sources_ifdef(CONFIG_RF_TRANSCEIVER_HMC630X ${CMAKE_CURRENT_SOURCE_DIR}/hmc630x/hmc630x.c)
no_os_sources_ifdef(CONFIG_RF_TRANSCEIVER_IIO_HMC630X ${CMAKE_CURRENT_SOURCE_DIR}/hmc630x/iio_hmc630x.c)
target_include_directories(no-os PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/hmc630x)

# koror (adrv904x) — top-level wrapper + full vendor API tree
# FLAG (shared driver change): Added recurse helpers to compile the full vendor
# API tree under koror/ (common/adi_{error,hal,logging}/, devices/adrv904x/
# private/src/ and public/src/).  The legacy Make used SRC_DIRS+=koror which
# compiled all .c files recursively; CMake needs explicit registration.
no_os_sources_dir_recurse_ifdef(CONFIG_RF_TRANSCEIVER_ADRV904X
    ${CMAKE_CURRENT_SOURCE_DIR}/koror)
no_os_include_dir_recurse_ifdef(CONFIG_RF_TRANSCEIVER_ADRV904X
    ${CMAKE_CURRENT_SOURCE_DIR}/koror)

# palma (adrv903x) — top-level wrapper + full vendor API tree
# FLAG (shared driver change): Added recurse helpers to compile the full vendor
# API tree under palma/ (common/adi_{error,hal,logging}/, devices/adrv903x/
# private/src/ and public/src/).  The legacy Make used SRC_DIRS+=palma which
# compiled all .c files recursively; CMake needs explicit registration.
no_os_sources_dir_recurse_ifdef(CONFIG_RF_TRANSCEIVER_ADRV903X
    ${CMAKE_CURRENT_SOURCE_DIR}/palma)
no_os_include_dir_recurse_ifdef(CONFIG_RF_TRANSCEIVER_ADRV903X
    ${CMAKE_CURRENT_SOURCE_DIR}/palma)

# madura (adrv9025) — top-level wrapper + full vendor API tree
# FLAG (shared driver change): Added recurse helpers to compile the full vendor
# API tree under madura/ (common/adi_{error,hal,logging}/, devices/adrv9025/
# private/src/ and public/src/).  The legacy Make used SRC_DIRS+=madura which
# compiled all .c files recursively; CMake needs explicit registration.
no_os_sources_dir_recurse_ifdef(CONFIG_RF_TRANSCEIVER_ADRV9025
    ${CMAKE_CURRENT_SOURCE_DIR}/madura)
no_os_include_dir_recurse_ifdef(CONFIG_RF_TRANSCEIVER_ADRV9025
    ${CMAKE_CURRENT_SOURCE_DIR}/madura)

# navassa (adrv9002) — top-level wrapper + full vendor API tree
# FLAG (shared driver change): Switched from two explicit sources to recurse
# helpers to compile the full vendor API tree under navassa/ (common/, third_party/,
# devices/adrv9001/private/src/ and public/src/). The legacy Make used
# SRC_DIRS+=navassa which compiled all .c files recursively; CMake needs explicit
# registration via these helpers to do the same.
no_os_sources_dir_recurse_ifdef(CONFIG_RF_TRANSCEIVER_ADRV9002
    ${CMAKE_CURRENT_SOURCE_DIR}/navassa)
no_os_include_dir_recurse_ifdef(CONFIG_RF_TRANSCEIVER_ADRV9002
    ${CMAKE_CURRENT_SOURCE_DIR}/navassa)

# niue (adrv910x) — top-level wrapper + vendor API tree (common/,
# devices/adrv910x/ and platforms/). The vendor files are kept unmodified,
# so the sources that do not belong in a no-OS build are filtered out here:
# - *_ps2.c, *_PS2.c: the PS2 (on-chip Cortex-M4) side of the API and its
#   platform layer (platforms/PS2/, platforms/adi_platform_PS2.c), built into
#   PS2 firmware
# - platforms/adi_platform.c: the HAL function pointers it defines are
#   provided by the project's no_os_platform.c
if(CONFIG_RF_TRANSCEIVER_ADRV910X)
    file(GLOB_RECURSE _niue_sources ${CMAKE_CURRENT_SOURCE_DIR}/niue/*.c)
    list(FILTER _niue_sources EXCLUDE REGEX
        "_[pP][sS]2\\.c$|/platforms/adi_platform\\.c$|/iio_adrv910x\\.c$")
    target_sources(no-os PRIVATE ${_niue_sources})
endif()
no_os_sources_ifdef(CONFIG_RF_TRANSCEIVER_IIO_ADRV910X ${CMAKE_CURRENT_SOURCE_DIR}/niue/iio_adrv910x.c)
no_os_include_dir_recurse_ifdef(CONFIG_RF_TRANSCEIVER_ADRV910X
    ${CMAKE_CURRENT_SOURCE_DIR}/niue)

# talise (adrv9009) — top-level wrapper + full vendor API tree
# FLAG (shared driver change): Switched from two explicit sources to recurse
# helpers to compile the full vendor API tree under talise/ (top-level
# adrv9009.c/adrv9009_conv.c wrappers + api/*.c with all talise vendor
# functions). The legacy Make arm_src.mk listed all api/*.c explicitly and
# mb_src.mk used SRC_DIRS+=talise recursively; CMake needs recurse registration
# to do the same. Also adds recurse include so talise/api/ headers are found.
no_os_sources_dir_recurse_ifdef(CONFIG_RF_TRANSCEIVER_ADRV9009
    ${CMAKE_CURRENT_SOURCE_DIR}/talise)
no_os_include_dir_recurse_ifdef(CONFIG_RF_TRANSCEIVER_ADRV9009
    ${CMAKE_CURRENT_SOURCE_DIR}/talise)

# ad9088 (apollo) — no-OS wrapper + full vendor API tree
# FLAG (shared driver change): sources use the recurse helper like the other
# vendor trees above, but the includes are listed by hand and must stay that
# way.  The vendor API ships one register-bitfield header set per silicon
# revision under private/inc/bitfields/{a0,b0}.
no_os_sources_dir_recurse_ifdef(CONFIG_RF_TRANSCEIVER_AD9088
    ${CMAKE_CURRENT_SOURCE_DIR}/ad9088)

if(CONFIG_RF_TRANSCEIVER_AD9088)
    target_include_directories(no-os PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/ad9088
        ${CMAKE_CURRENT_SOURCE_DIR}/ad9088/adi_inc
        ${CMAKE_CURRENT_SOURCE_DIR}/ad9088/adi_utils/inc
        ${CMAKE_CURRENT_SOURCE_DIR}/ad9088/private/inc
        ${CMAKE_CURRENT_SOURCE_DIR}/ad9088/public/inc)

    target_include_directories(no-os PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/ad9088/private/inc/bitfields/b0)
endif()
