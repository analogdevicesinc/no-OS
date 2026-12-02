add_executable(ad5766-sdz-capi)

target_sources(ad5766-sdz-capi PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src/main.c
    ${CMAKE_CURRENT_SOURCE_DIR}/src/ad5766_core.c
    ${CMAKE_CURRENT_SOURCE_DIR}/src/stress.c
)

target_include_directories(ad5766-sdz-capi PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_link_libraries(ad5766-sdz-capi no-os)

config_platform_sdk(ad5766-sdz-capi)
add_flash_target(ad5766-sdz-capi)
post_build_config(ad5766-sdz-capi)
