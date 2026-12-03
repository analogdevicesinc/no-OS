# ADRV910X (Niue) firmware images.
#
# The PS1 ARM firmware and the stream processor image are vendor binaries. They
# are linked into the application as objects (see cmake/FirmwareBlob.cmake)
# rather than converted to C arrays, and the project passes them to the driver
# through the ADRV910X_FW_START() / ADRV910X_FW_SIZE() macros of adrv910x.h.
#
# adrv910x_add_firmware() registers both against one executable target:
#
#     include(${NO_OS_DIR}/drivers/rf-transceiver/niue/adrv910x_firmware.cmake)
#     adrv910x_add_firmware(my_project)
#
# ARM_FW and STREAM override the images. A bare file name is resolved against
# firmware/ next to this module, and an absolute path is used as given. The
# images are always embedded as arm_fw.bin and stream.bin, so swapping them
# never changes the symbols the project refers to:
#
#     adrv910x_add_firmware(my_project ARM_FW /path/to/other_arm_fw.bin)
#
# This is a standalone module rather than part of
# drivers/rf-transceiver/CMakeLists.txt because the top-level CMakeLists adds
# projects/ before drivers/: a function defined under drivers/ would not exist
# yet when a project's CMakeLists.txt runs.

function(adrv910x_add_firmware TARGET_NAME)
    cmake_parse_arguments(ADRV910X_FW "" "ARM_FW;STREAM" "" ${ARGN})

    if(ADRV910X_FW_UNPARSED_ARGUMENTS)
        message(FATAL_ERROR
            "adrv910x_add_firmware(${TARGET_NAME}): unexpected argument(s) "
            "'${ADRV910X_FW_UNPARSED_ARGUMENTS}'.")
    endif()

    set(_fw_dir "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/firmware")

    # Symbol root: the path objcopy is handed decides the _binary_* names and
    # must match ADRV910X_FW_SYM() in adrv910x.h.
    set(_sym_root "drivers/rf-transceiver/niue/firmware")

    if(NOT ADRV910X_FW_ARM_FW)
        set(ADRV910X_FW_ARM_FW "adrv9104_arm_fw.bin")
    endif()
    if(NOT ADRV910X_FW_STREAM)
        set(ADRV910X_FW_STREAM "adrv9104_stream.bin")
    endif()

    foreach(_img ARM_FW STREAM)
        if(NOT IS_ABSOLUTE "${ADRV910X_FW_${_img}}")
            set(ADRV910X_FW_${_img} "${_fw_dir}/${ADRV910X_FW_${_img}}")
        endif()
    endforeach()

    no_os_add_firmware_blob(${TARGET_NAME}
        SOURCE      "${ADRV910X_FW_ARM_FW}"
        SYMBOL_PATH "${_sym_root}/arm_fw.bin")
    no_os_add_firmware_blob(${TARGET_NAME}
        SOURCE      "${ADRV910X_FW_STREAM}"
        SYMBOL_PATH "${_sym_root}/stream.bin")
endfunction()
