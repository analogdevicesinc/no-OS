add_executable(adrv910x)

target_sources(adrv910x PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src/common/common_data.c
    ${CMAKE_CURRENT_SOURCE_DIR}/src/common/hal/no_os_platform.c
    ${CMAKE_CURRENT_SOURCE_DIR}/src/platform/${PLATFORM}/main.c
)

if(CONFIG_ADRV910X_BASIC_EXAMPLE)
    target_sources(adrv910x PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src/examples/basic_example/basic_example.c
    )
    target_include_directories(adrv910x PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/src/examples/basic_example
    )
endif()

if(CONFIG_ADRV910X_DMA_EXAMPLE)
    target_sources(adrv910x PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src/examples/dma_example/dma_example.c
    )
    if(CONFIG_ADRV910X_SSI_RAMP_TEST)
        target_compile_definitions(adrv910x PRIVATE ADRV910X_SSI_RAMP_TEST)
    endif()
    target_include_directories(adrv910x PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/src/examples/dma_example
    )
endif()

if(CONFIG_ADRV910X_IIO_EXAMPLE)
    target_sources(adrv910x PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src/examples/iio_example/iio_example.c
    )
    target_include_directories(adrv910x PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/src/examples/iio_example
    )
endif()

# Device profile matching the SSI type of the HDL design, selected by the
# board configuration (zcu102: CMOS, zcu102_lvds: LVDS).
if(CONFIG_ADRV910X_CMOS_PROFILE)
    set(ADRV910X_PROFILE_DIR cmos)
else()
    set(ADRV910X_PROFILE_DIR lvds)
endif()
target_include_directories(adrv910x PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/src/common/firmware/${ADRV910X_PROFILE_DIR}
)

target_include_directories(adrv910x PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/src/common
    ${CMAKE_CURRENT_SOURCE_DIR}/src/common/hal
    ${CMAKE_CURRENT_SOURCE_DIR}/src/common/firmware
    ${CMAKE_CURRENT_SOURCE_DIR}/src/platform
    ${CMAKE_CURRENT_SOURCE_DIR}/src/platform/${PLATFORM}
)

# Compiler flags carried over from the legacy src.mk CFLAGS. These go on the
# no-os target, not adrv910x: the niue vendor API sources compile into the
# no-os library, so a PRIVATE define on the project target would not reach
# them.
target_compile_definitions(no-os PUBLIC
    ADI_DYNAMIC_PROFILE_LOAD
    ADI_COMMON_VERBOSE=1
    ADI_ADRV9001_ARM_VERBOSE
    ADI_VALIDATE_PARAMS
)

# The niue driver (in no-os library) includes the project-supplied
# no_os_platform.h. It must be on the no-os include path.
target_include_directories(no-os PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/src/common/hal
)

# Vitis 2025+ generates an SDT BSP whose driver config tables are keyed by base
# address. Opt in so no-os is compiled with -DSDT when the BSP is SDT; without
# it the PS SPI/GPIO config structures are read with the wrong layout.
set(NOOS_XILINX_SDT ON)

# PS1 ARM firmware and stream images, linked in as objects
include(${NO_OS_DIR}/drivers/rf-transceiver/niue/adrv910x_firmware.cmake)
adrv910x_add_firmware(adrv910x)

config_platform_sdk(adrv910x)
add_flash_target(adrv910x)
post_build_config(adrv910x)
target_link_libraries(adrv910x no-os)
