# CAPI backends for ADI AXI soft-IP cores.
#
# These are not a build PLATFORM: the active platform is still the PS vendor
# (e.g. xilinx). Each backend owns its core's register map and accesses it
# through capi_io_*(), following the matching drivers/axi_core driver but
# calling only CAPI services. drivers/CMakeLists.txt adds this directory when
# CONFIG_CAPI_AXI_CORE is set.

# DMA — ADI AXI DMAC (capi_axi_dmac). Self-contained: the backend owns the
# DMAC register map, so it needs no no-OS axi_core driver. Gated only on the
# neutral CONFIG_CAPI_DMA.
no_os_sources_ifdef(CONFIG_CAPI_DMA ${CMAKE_CURRENT_SOURCE_DIR}/capi_axi_dmac.c)

# SPI — ADI SPI Engine (capi_axi_spi_engine). Self-contained: the backend owns
# the SPI Engine register and command map; the clock, trigger and offload DMA
# are peer CAPI handles. Gated only on the neutral CONFIG_CAPI_SPI.
no_os_sources_ifdef(CONFIG_CAPI_SPI ${CMAKE_CURRENT_SOURCE_DIR}/capi_axi_spi_engine.c)

# CLK — ADI AXI CLKGEN. Self-contained: the backend owns the CLKGEN register
# map. The core wraps a Xilinx MMCM/PLL (hdl ad_mmcm_drp) and is only packaged
# for Vivado, so it is built only on the xilinx platform. Gated on
# CONFIG_CAPI_CLK.
if(PLATFORM STREQUAL "xilinx")
	no_os_sources_ifdef(CONFIG_CAPI_CLK ${CMAKE_CURRENT_SOURCE_DIR}/capi_axi_clkgen.c)
elseif(CONFIG_CAPI_CLK)
	message(STATUS "drivers/capi_axi_core: capi_axi_clkgen skipped, AXI CLKGEN "
		"exists only on Xilinx fabric (PLATFORM=${PLATFORM})")
endif()

# TIMER (PWM mode) — ADI AXI PWM generator (offload trigger). Self-contained:
# the backend owns the PWM generator register map. Gated only on
# CONFIG_CAPI_TIMER.
no_os_sources_ifdef(CONFIG_CAPI_TIMER ${CMAKE_CURRENT_SOURCE_DIR}/capi_axi_timer_pwmgen.c)

# capi_io_*() expand to the capi_platform.h CAPI_PLATFORM_IO_* macros, which
# the active platform binds in capi/platform/<platform>/<platform>_capi_platform.h.
# Without one the capi_platform.h defaults read 0 and drop writes, so refuse to
# configure.
set(CAPI_AXI_IO_HEADER ${PLATFORM}_capi_platform.h)
if(NOT EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/../../capi/platform/${PLATFORM}/${CAPI_AXI_IO_HEADER})
	message(FATAL_ERROR "drivers/capi_axi_core needs capi/platform/${PLATFORM}/"
		"${CAPI_AXI_IO_HEADER} to bind the CAPI_PLATFORM_IO_* accessors")
endif()
# Force-include capi_io.h (which brings in the capi_platform.h defaults), then
# the platform header that replaces them, so the sources' own
# #include "capi_io.h" is a no-op.
set_source_files_properties(
	${CMAKE_CURRENT_SOURCE_DIR}/capi_axi_dmac.c
	${CMAKE_CURRENT_SOURCE_DIR}/capi_axi_spi_engine.c
	${CMAKE_CURRENT_SOURCE_DIR}/capi_axi_clkgen.c
	${CMAKE_CURRENT_SOURCE_DIR}/capi_axi_timer_pwmgen.c
	TARGET_DIRECTORY no-os
	PROPERTIES COMPILE_OPTIONS "-include;capi_io.h;-include;${CAPI_AXI_IO_HEADER}")

target_include_directories(no-os PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
