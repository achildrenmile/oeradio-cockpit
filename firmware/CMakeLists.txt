cmake_minimum_required(VERSION 3.16)

# The version shown on the device and compared by updates: from the tag firmware-vX.Y.Z,
# or set with -DPROJECT_VER=X.Y.Z. Builds without it never offer themselves an update.
if(NOT DEFINED PROJECT_VER)
    execute_process(
        COMMAND git describe --tags --match "firmware-v*" --dirty
        WORKING_DIRECTORY ${CMAKE_CURRENT_LIST_DIR}
        OUTPUT_VARIABLE PROJECT_VER OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)
    string(REGEX REPLACE "^firmware-v" "" PROJECT_VER "${PROJECT_VER}")
    if(PROJECT_VER STREQUAL "")
        set(PROJECT_VER "dev")
    endif()
endif()

include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(oeradio-cockpit)
