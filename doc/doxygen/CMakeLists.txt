cmake_minimum_required(VERSION 3.14)
project(doc)

find_program(DOXYGEN_PATH doxygen)
if (NOT DOXYGEN_PATH)
    message(FATAL_ERROR "Doxygen not found!")
endif()

set(SOURCES_DIR ${CMAKE_CURRENT_SOURCE_DIR}/../../)
set(DOXY_WORKING_DIR ${CMAKE_CURRENT_BINARY_DIR}/doxygen_doc)

set(PROJECT_NAME "no-OS")
set(DOCTOOLS_REPOSITORY "no-OS")
set(DOCTOOLS_ASSETS_DIR ${CMAKE_CURRENT_BINARY_DIR}/doctools-assets)

include(FetchContent)
FetchContent_Declare(doxygen_awesome_css
    GIT_REPOSITORY https://github.com/jothepro/doxygen-awesome-css.git
    GIT_TAG 46483f1e5a70ffb9ecd3b82d0a1cd1b24edf13da
)
FetchContent_MakeAvailable(doxygen_awesome_css)
set(AWESOME_DOXYGEN_BASE ${doxygen_awesome_css_SOURCE_DIR})

set(DOCTOOLS_STATIC_URL "https://analogdevicesinc.github.io/doctools/_static"
    CACHE STRING "Base URL of the doctools static assets")

function(fetch_doctools_asset asset)
    file(DOWNLOAD
        "${DOCTOOLS_STATIC_URL}/${asset}"
        "${DOCTOOLS_ASSETS_DIR}/${asset}"
        STATUS download_status
        TLS_VERIFY ON
    )
    list(GET download_status 0 download_code)
    if(NOT download_code EQUAL 0)
        list(GET download_status 1 download_error)
        message(FATAL_ERROR "Could not download asset ${asset}: ${download_error}")
    endif()
endfunction()

fetch_doctools_asset(doxygen/header.html.in)
configure_file("${DOCTOOLS_ASSETS_DIR}/doxygen/header.html.in"
    "${DOXY_WORKING_DIR}/header.html" @ONLY
)

#Source files paths to be included for documentation generation
set(DOCUMENTED_FILES
    "${CMAKE_CURRENT_SOURCE_DIR}/projects_page.dox \\
    ${CMAKE_CURRENT_SOURCE_DIR}/drivers_page.dox \\
    ${CMAKE_CURRENT_SOURCE_DIR}/license_page.dox \\
    ${CMAKE_CURRENT_SOURCE_DIR}/mainpage.dox \\
    ${SOURCES_DIR}/include \\
    ${SOURCES_DIR}/iio \\
    ${SOURCES_DIR}/drivers \\
    ${SOURCES_DIR}/projects \\
 ")

set(EXCLUDE_FILES
    "${SOURCES_DIR}/drivers/rf-transceiver/talise \\
    ${SOURCES_DIR}/drivers/rf-transceiver/navassa \\
    ${SOURCES_DIR}/drivers/rf-transceiver/madura \\
    ${SOURCES_DIR}/drivers/rf-transceiver/koror \\
    ${SOURCES_DIR}/drivers/rf-transceiver/palma \\
    ${SOURCES_DIR}/drivers/rf-transceiver/niue \\
    ${SOURCES_DIR}/drivers/adc/ad9081/api \\
    ${SOURCES_DIR}/drivers/adc/ad9083/ad9083_api \\
    ${SOURCES_DIR}/drivers/rf-transceiver/ad9088/public \\
    ${SOURCES_DIR}/drivers/rf-transceiver/ad9088/private \\
    ${SOURCES_DIR}/drivers/rf-transceiver/ad9088/adi_utils \\
    ${SOURCES_DIR}/drivers/rf-transceiver/ad9088/adi_inc \\
    ${SOURCES_DIR}/drivers/afe/ad5940 \\
")

set(EXCLUDE_PATT
    "*/hal/stm32/* \\
")

configure_file(
    DoxygenLayoutIn.xml
    ${DOXY_WORKING_DIR}/DoxygenLayout.xml
)

configure_file(
    Doxyfile.in
    ${DOXY_WORKING_DIR}/Doxyfile.doxy
)

add_custom_target(doc
    COMMAND ${DOXYGEN_PATH} Doxyfile.doxy
    COMMAND ${CMAKE_COMMAND} -E make_directory ${DOXY_WORKING_DIR}/html
    WORKING_DIRECTORY ${DOXY_WORKING_DIR}
)
