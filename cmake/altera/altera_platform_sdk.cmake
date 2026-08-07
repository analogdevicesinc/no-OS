# Altera/Nios V platform SDK integration for the CMake build.
#
# This is a compatibility layer for Intel FPGA / Nios V BSP-based builds.
# It is intentionally opt-in and does not alter the existing legacy Altera
# platform behavior. When no BSP path is provided explicitly, the integration
# will try to generate a BSP from the local Nios V example design using the
# Intel `niosv-bsp` tool.
#
# Required environment variables:
#   ALTERA_NIOSV_REPO_DIR - path to the Intel Nios V example design
#
# Optional environment variables:
#   ALTERA_BSP_DIR        - override: path to a pre-built BSP (skips generation)
#   ALTERA_NIOSV_HOME     - niosv install directory (niosv-bsp found inside)
#   ALTERA_NIOSV_BSP      - legacy: direct path to the niosv-bsp executable
#   ALTERA_NIOSV_QPF      - project file relative to REPO_DIR (default: hw/top.qpf)
#   ALTERA_NIOSV_VDS      - system file relative to REPO_DIR
#                           (default: hw/src/vds/qsys_top/qsys_top.vds)
#   ALTERA_CPU_NAME       - optional CPU name for debug messages
#   ALTERA_BSP_LIB        - override: path to a pre-built libhal2_bsp.a
#
# Cache options:
#   ALTERA_BSP_ALT_LOAD   - keep alt_load() in a generated BSP (default OFF)

include(ExternalProject)

option(ALTERA_BSP_ALT_LOAD
    "Keep alt_load() enabled in a generated Nios V BSP (boot from flash). Off for JTAG download."
    OFF)

function(_altera_resolve_tool_path OUT_VAR TOOL_NAME)
    if(NOT DEFINED CMAKE_C_COMPILER OR CMAKE_C_COMPILER STREQUAL "")
        set(${OUT_VAR} "" PARENT_SCOPE)
        return()
    endif()

    get_filename_component(_altera_compiler_dir "${CMAKE_C_COMPILER}" DIRECTORY)
    get_filename_component(_altera_compiler_name "${CMAKE_C_COMPILER}" NAME)

    set(_altera_candidate_names "${TOOL_NAME}")
    string(REGEX REPLACE "(-gcc|-g\\+\\+|-cc|-clang|-clang\\+\\+)$" "" _altera_tool_prefix "${_altera_compiler_name}")
    if(_altera_tool_prefix AND NOT _altera_tool_prefix STREQUAL "${_altera_compiler_name}")
        list(APPEND _altera_candidate_names "${_altera_tool_prefix}-${TOOL_NAME}")
    endif()
    if(TOOL_NAME STREQUAL "g++" AND _altera_compiler_name MATCHES "gcc$")
        string(REGEX REPLACE "gcc$" "g++" _altera_prefixed_name "${_altera_compiler_name}")
        list(APPEND _altera_candidate_names "${_altera_prefixed_name}")
    endif()

    if(_altera_compiler_dir)
        foreach(_altera_candidate_name IN LISTS _altera_candidate_names)
            set(_altera_candidate_path "${_altera_compiler_dir}/${_altera_candidate_name}")
            if(EXISTS "${_altera_candidate_path}")
                set(${OUT_VAR} "${_altera_candidate_path}" PARENT_SCOPE)
                return()
            endif()
        endforeach()
    endif()

    find_program(_altera_resolved NAMES ${_altera_candidate_names} PATHS "${_altera_compiler_dir}" NO_DEFAULT_PATH)
    if(_altera_resolved)
        set(${OUT_VAR} "${_altera_resolved}" PARENT_SCOPE)
    else()
        set(${OUT_VAR} "" PARENT_SCOPE)
    endif()
endfunction()

function(_altera_resolve_bsp_dir OUT_VAR)
    # A pre-built BSP given with ALTERA_BSP_DIR replaces generation entirely.
    # One that does not look like a BSP is an error: falling back to
    # generation would silently build against a different BSP.
    if(DEFINED ENV{ALTERA_BSP_DIR} AND NOT "$ENV{ALTERA_BSP_DIR}" STREQUAL "")
        set(_bsp_dir "$ENV{ALTERA_BSP_DIR}")
        if(NOT EXISTS "${_bsp_dir}/system.h")
            message(FATAL_ERROR "ALTERA_BSP_DIR is set to ${_bsp_dir}, which has no system.h. Point it at a generated Nios V BSP, or unset it to generate one from ALTERA_NIOSV_REPO_DIR.")
        endif()
        set(${OUT_VAR} "${_bsp_dir}" PARENT_SCOPE)
        return()
    endif()

    set(_repo_dir "$ENV{ALTERA_NIOSV_REPO_DIR}")
    if(_repo_dir STREQUAL "")
        message(FATAL_ERROR "Neither ALTERA_BSP_DIR nor ALTERA_NIOSV_REPO_DIR is set. Export ALTERA_NIOSV_REPO_DIR (the Nios V design to generate the BSP from) or ALTERA_BSP_DIR (an already-generated BSP) before configuring the build.")
    endif()

    if(NOT EXISTS "${_repo_dir}")
        message(FATAL_ERROR "Nios V design repository not found: ${_repo_dir}")
    endif()

    # Resolve design file paths (configurable for non-standard layouts)
    if(DEFINED ENV{ALTERA_NIOSV_QPF} AND NOT "$ENV{ALTERA_NIOSV_QPF}" STREQUAL "")
        set(_qpf "$ENV{ALTERA_NIOSV_QPF}")
    else()
        set(_qpf "hw/top.qpf")
    endif()
    if(DEFINED ENV{ALTERA_NIOSV_VDS} AND NOT "$ENV{ALTERA_NIOSV_VDS}" STREQUAL "")
        set(_vds "$ENV{ALTERA_NIOSV_VDS}")
    else()
        set(_vds "hw/src/vds/qsys_top/qsys_top.vds")
    endif()
    foreach(_design_file IN ITEMS "${_qpf}" "${_vds}")
        if(NOT EXISTS "${_repo_dir}/${_design_file}")
            message(FATAL_ERROR "Nios V design file not found: ${_repo_dir}/${_design_file}")
        endif()
    endforeach()

    # JTAG download (niosv-download) writes every section to its own address,
    # so the image must not rely on alt_load() copying sections at boot.
    set(_bsp_cmds "")
    if(NOT ALTERA_BSP_ALT_LOAD)
        foreach(_setting IN ITEMS
            enable_alt_load
            enable_alt_load_copy_rodata
            enable_alt_load_copy_rwdata
            enable_alt_load_copy_exceptions
        )
            list(APPEND _bsp_cmds "--cmd=set_setting hal.linker.${_setting} false")
        endforeach()
    endif()

    # The BSP is generated from the system description: the .vds file and the
    # .ip files next to it, plus the Quartus project. A fingerprint of those
    # and of the settings passed to niosv-bsp is kept with the BSP, so an HDL
    # change regenerates it instead of building against a stale memory map.
    # Listing them as configure dependencies re-runs this check on the next
    # build after any of them changes.
    get_filename_component(_vds_dir "${_repo_dir}/${_vds}" DIRECTORY)
    file(GLOB_RECURSE _hw_inputs LIST_DIRECTORIES false "${_vds_dir}/*")
    list(APPEND _hw_inputs "${_repo_dir}/${_qpf}")
    list(SORT _hw_inputs)
    set_property(DIRECTORY "${CMAKE_SOURCE_DIR}" APPEND PROPERTY
        CMAKE_CONFIGURE_DEPENDS ${_hw_inputs})
    string(JOIN "\n" _bsp_key ${_bsp_cmds})
    foreach(_hw_input IN LISTS _hw_inputs)
        file(SHA256 "${_hw_input}" _hw_hash)
        file(RELATIVE_PATH _hw_rel "${_repo_dir}" "${_hw_input}")
        string(APPEND _bsp_key "\n${_hw_hash}  ${_hw_rel}")
    endforeach()
    string(SHA256 _bsp_key "${_bsp_key}")

    set(_bsp_dir "${_repo_dir}/sw/bsp")
    set(_bsp_stamp "${_bsp_dir}/.no-os-bsp.sha256")
    if(EXISTS "${_bsp_dir}/system.h" AND EXISTS "${_bsp_stamp}")
        file(READ "${_bsp_stamp}" _bsp_old_key)
        string(STRIP "${_bsp_old_key}" _bsp_old_key)
        if(_bsp_old_key STREQUAL _bsp_key)
            set(${OUT_VAR} "${_bsp_dir}" PARENT_SCOPE)
            return()
        endif()
        message(STATUS "Nios V design or BSP settings changed; regenerating ${_bsp_dir}")
    elseif(EXISTS "${_bsp_dir}/system.h")
        message(STATUS "No record of what ${_bsp_dir} was generated from; regenerating it")
    endif()

    # Locate an existing BSP settings file to reuse (e.g. from a previous
    # generation, or preserved alongside the design under bsp_orig/bsp_old).
    # If none exists, niosv-bsp itself can create a fresh settings.bsp from
    # scratch given just the hardware design (-p/-s) below, so this is not
    # a fatal condition.
    set(_settings_bsp "${_bsp_dir}/settings.bsp")
    foreach(_settings_candidate IN ITEMS
        "${_bsp_dir}/settings.bsp"
        "${_repo_dir}/sw/bsp_orig/settings.bsp"
        "${_repo_dir}/sw/bsp_old/settings.bsp"
    )
        if(EXISTS "${_settings_candidate}")
            set(_settings_bsp "${_settings_candidate}")
            break()
        endif()
    endforeach()

    file(MAKE_DIRECTORY "${_bsp_dir}")
    if(NOT EXISTS "${_bsp_dir}/settings.bsp" AND NOT "${_settings_bsp}" STREQUAL "${_bsp_dir}/settings.bsp")
        file(COPY "${_settings_bsp}" DESTINATION "${_bsp_dir}")
        set(_settings_bsp "${_bsp_dir}/settings.bsp")
    endif()

    # Locate niosv-bsp tool: ALTERA_NIOSV_HOME/bin → ALTERA_NIOSV_BSP → PATH
    # NO_CACHE is required here: find_program() caches its result by variable
    # name, and a cached hit/miss from an earlier configure (e.g. while the
    # env vars below were still being set up) would otherwise be reused
    # silently on later configures instead of being re-searched.
    # Note: the variable must stay *unset* (not set to "") going into the
    # first find_program() call below — find_program() treats a variable
    # already holding a defined value (even an empty string) as "already
    # resolved" and skips the search entirely, regardless of NO_CACHE.
    unset(_niosv_bsp_executable)
    if(DEFINED ENV{ALTERA_NIOSV_HOME} AND NOT "$ENV{ALTERA_NIOSV_HOME}" STREQUAL "")
        find_program(_niosv_bsp_executable NAMES niosv-bsp
            HINTS "$ENV{ALTERA_NIOSV_HOME}/bin" NO_DEFAULT_PATH NO_CACHE)
    endif()
    if(NOT _niosv_bsp_executable AND DEFINED ENV{ALTERA_NIOSV_BSP} AND NOT "$ENV{ALTERA_NIOSV_BSP}" STREQUAL "")
        set(_niosv_bsp_executable "$ENV{ALTERA_NIOSV_BSP}")
    endif()
    if(NOT _niosv_bsp_executable)
        find_program(_niosv_bsp_executable NAMES niosv-bsp NO_CACHE)
    endif()
    if(NOT _niosv_bsp_executable)
        message(FATAL_ERROR "Unable to find niosv-bsp. Set ALTERA_NIOSV_HOME or ALTERA_NIOSV_BSP.")
    endif()

    message(STATUS "Generating Intel FPGA / Nios V BSP in ${_bsp_dir}")
    file(REMOVE "${_bsp_stamp}")
    execute_process(
        COMMAND "${CMAKE_COMMAND}" -E chdir "${_repo_dir}"
            "${_niosv_bsp_executable}" -c -t=hal
            -p=${_qpf} -s=${_vds} ${_bsp_cmds} "${_settings_bsp}"
        RESULT_VARIABLE _bsp_result
        OUTPUT_VARIABLE _bsp_stdout
        ERROR_VARIABLE _bsp_stderr
        TIMEOUT 120
    )
    if(NOT _bsp_result EQUAL 0)
        message(FATAL_ERROR "Failed to generate Nios V BSP from ${_repo_dir}\n"
            "stdout:\n${_bsp_stdout}\nstderr:\n${_bsp_stderr}")
    endif()

    if(NOT EXISTS "${_bsp_dir}/system.h")
        message(FATAL_ERROR "Nios V BSP generation completed but ${_bsp_dir}/system.h was not produced.")
    endif()

    file(WRITE "${_bsp_stamp}" "${_bsp_key}\n")
    set(${OUT_VAR} "${_bsp_dir}" PARENT_SCOPE)
endfunction()

function(config_altera_sdk BUILD_TARGET)
    set(_toolchain_cc "${CMAKE_C_COMPILER}")
    if(NOT EXISTS "${_toolchain_cc}")
        message(FATAL_ERROR "Compiler tool does not exist: ${_toolchain_cc}")
    endif()

    _altera_resolve_bsp_dir(_bsp_dir)
    set(_cpu_name "$ENV{ALTERA_CPU_NAME}")
    if(_cpu_name STREQUAL "")
        set(_cpu_name "niosv")
    endif()

    if(NOT EXISTS "${_bsp_dir}/system.h")
        message(FATAL_ERROR "Generated BSP directory does not look valid: ${_bsp_dir} (missing system.h)")
    endif()

    # The BSP directory usually contains the generated HAL and driver headers.
    set(_bsp_inc
        "${_bsp_dir}"
        "${_bsp_dir}/HAL/inc"
        "${_bsp_dir}/drivers/inc"
    )
    set(_bsp_linker_script "${_bsp_dir}/linker.x")

    # A generated BSP has alt_load() off unless asked for; one given with
    # ALTERA_BSP_DIR is used as it is, so say when it would break a JTAG
    # download instead of leaving it to fail on the board.
    if(NOT ALTERA_BSP_ALT_LOAD AND EXISTS "${_bsp_linker_script}")
        file(STRINGS "${_bsp_linker_script}" _bsp_alt_load
            REGEX "alt_load\\(\\) facility is enabled")
        if(_bsp_alt_load)
            message(WARNING "The Nios V BSP in ${_bsp_dir} has alt_load() enabled, "
                "so an image loaded with niosv-download will not run. Regenerate it "
                "with hal.linker.enable_alt_load false, or configure with "
                "-DALTERA_BSP_ALT_LOAD=ON if the design boots from flash.")
        endif()
    endif()

    set(_project_platform_inc
        "${CMAKE_CURRENT_SOURCE_DIR}/src/platform/${PLATFORM}"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/platform"
    )

    target_include_directories(no-os PUBLIC ${_bsp_inc} ${_project_platform_inc})
    target_include_directories(${BUILD_TARGET} PUBLIC ${_bsp_inc} ${_project_platform_inc})

    # The BSP's HAL library. A pre-built one can be given with ALTERA_BSP_LIB
    # (the CI cache does); otherwise it is built from the BSP's own
    # CMakeLists.txt as part of this build, with the same compiler and build
    # type, so it always matches the BSP it was generated with.
    if(DEFINED ENV{ALTERA_BSP_LIB} AND NOT "$ENV{ALTERA_BSP_LIB}" STREQUAL "")
        set(_bsp_archive "$ENV{ALTERA_BSP_LIB}")
        if(NOT EXISTS "${_bsp_archive}")
            message(FATAL_ERROR "ALTERA_BSP_LIB is set to ${_bsp_archive}, which does not exist.")
        endif()
    else()
        # One build directory per BSP: a CMake build directory is tied to its
        # source directory, so switching BSPs must not reuse it.
        string(SHA256 _bsp_dir_id "${_bsp_dir}")
        string(SUBSTRING "${_bsp_dir_id}" 0 12 _bsp_dir_id)
        set(_bsp_build_dir "${CMAKE_BINARY_DIR}/altera_bsp/${_bsp_dir_id}")
        set(_bsp_archive "${_bsp_build_dir}/libhal2_bsp.a")
        # The BSP's toolchain.cmake names the tools without a path, so put
        # this build's toolchain first on PATH for the BSP build.
        get_filename_component(_toolchain_dir "${_toolchain_cc}" DIRECTORY)
        set(_bsp_env "${CMAKE_COMMAND}" -E env "PATH=${_toolchain_dir}:$ENV{PATH}")
        set(_bsp_build_type "${CMAKE_BUILD_TYPE}")
        if(_bsp_build_type STREQUAL "")
            set(_bsp_build_type "Release")
        endif()
        if(NOT TARGET altera_hal_bsp)
            ExternalProject_Add(altera_hal_bsp
                SOURCE_DIR "${_bsp_dir}"
                BINARY_DIR "${_bsp_build_dir}"
                CMAKE_COMMAND ${_bsp_env} "${CMAKE_COMMAND}"
                CMAKE_ARGS "-DCMAKE_BUILD_TYPE=${_bsp_build_type}"
                BUILD_COMMAND ${_bsp_env} "${CMAKE_COMMAND}" --build <BINARY_DIR> --target hal2_bsp
                INSTALL_COMMAND ""
                BUILD_ALWAYS ON
                BUILD_BYPRODUCTS "${_bsp_archive}"
            )
        endif()
        add_dependencies(${BUILD_TARGET} altera_hal_bsp)
    endif()

    target_compile_definitions(${BUILD_TARGET} PRIVATE ALTERA_PLATFORM
        ALT_SINGLE_THREADED __hal__)
    set_target_properties(${BUILD_TARGET} PROPERTIES SUFFIX ".elf")
    target_link_options(${BUILD_TARGET} PRIVATE -nostdlib "-T${_bsp_linker_script}")
    # The plain target_link_libraries() signature, as the projects use: CMake
    # rejects a target that mixes it with the PUBLIC/PRIVATE keyword form.
    target_link_libraries(${BUILD_TARGET}
        -Wl,--start-group
        "${_bsp_archive}"
        -lc
        -lstdc++
        -lgcc
        -lm
        -Wl,--end-group
    )

    # Make the BSP headers visible to the generated configuration target too.
    target_include_directories(no-os PUBLIC ${CMAKE_CURRENT_BINARY_DIR}/build)

    set(ALTERA_CPU_NAME "${_cpu_name}" CACHE STRING "Intel FPGA / Nios V CPU name" FORCE)

    # Resolve auxiliary toolchain tools from the compiler path.
    _altera_resolve_tool_path(_toolchain_cxx "g++")
    _altera_resolve_tool_path(_toolchain_linker "ld")
    _altera_resolve_tool_path(_toolchain_size "size")
    _altera_resolve_tool_path(_toolchain_objcopy "objcopy")
    _altera_resolve_tool_path(_toolchain_objdump "objdump")

    if(_toolchain_linker)
        set(CMAKE_LINKER "${_toolchain_linker}" CACHE FILEPATH "Linker" FORCE)
    endif()
    if(_toolchain_size)
        set(CMAKE_SIZE "${_toolchain_size}" CACHE FILEPATH "Size tool" FORCE)
    endif()
    if(_toolchain_objcopy)
        set(CMAKE_OBJCOPY "${_toolchain_objcopy}" CACHE FILEPATH "Objcopy" FORCE)
    endif()
    if(_toolchain_objdump)
        set(CMAKE_OBJDUMP "${_toolchain_objdump}" CACHE FILEPATH "Objdump" FORCE)
    endif()

    message(STATUS "Configured Intel FPGA / Nios V BSP for ${_cpu_name}")
    message(STATUS "  BSP: ${_bsp_dir}")
    message(STATUS "  Compiler: ${_toolchain_cc}")
endfunction()
