# Altera (Nios V) CAPI backends.
#
# Only the Nios V HAL flow is supported; the whole directory is skipped
# otherwise so other Altera configurations are not affected.

if(NOT CONFIG_ALTERA_PLATFORM_NIOSV)
	return()
endif()

no_os_sources_ifdef(CONFIG_CAPI_ALLOC ${CMAKE_CURRENT_SOURCE_DIR}/altera_capi_alloc.c)
no_os_sources_ifdef(CONFIG_CAPI_TIME  ${CMAKE_CURRENT_SOURCE_DIR}/altera_capi_time.c)
no_os_sources_ifdef(CONFIG_CAPI_UART  ${CMAKE_CURRENT_SOURCE_DIR}/altera_capi_uart.c)
no_os_sources_ifdef(CONFIG_CAPI_GPIO  ${CMAKE_CURRENT_SOURCE_DIR}/altera_capi_gpio.c)
no_os_sources_ifdef(CONFIG_CAPI_IRQ   ${CMAKE_CURRENT_SOURCE_DIR}/altera_capi_irq.c)
no_os_sources_ifdef(CONFIG_CAPI_SPI   ${CMAKE_CURRENT_SOURCE_DIR}/altera_capi_spi.c)
no_os_sources_ifdef(CONFIG_CAPI_TIMER ${CMAKE_CURRENT_SOURCE_DIR}/altera_capi_timer.c)
no_os_sources_ifdef(CONFIG_CAPI_XCVR  ${CMAKE_CURRENT_SOURCE_DIR}/altera_capi_xcvr_gts.c)
no_os_sources_ifdef(CONFIG_CAPI_CACHE ${CMAKE_CURRENT_SOURCE_DIR}/altera_capi_cache.c)

target_include_directories(no-os PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
