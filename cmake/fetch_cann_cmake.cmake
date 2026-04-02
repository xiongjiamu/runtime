if(PROJECT_SOURCE_DIR)
    return()
endif()

if(FALSE AND CANN_3RD_LIB_PATH AND IS_DIRECTORY "${CANN_3RD_LIB_PATH}/cmake")
    include("${CANN_3RD_LIB_PATH}/cmake/function/prepare.cmake")
    return()
endif()

include(FetchContent)
set(CANN_CMAKE_TAG "1.0.0")
if(CANN_3RD_LIB_PATH AND EXISTS "${CANN_3RD_LIB_PATH}/cann-cmake-${CANN_CMAKE_TAG}.tar.gz")
    FetchContent_Declare(
        cann-cmake
        URL "${CANN_3RD_LIB_PATH}/cann-cmake-${CANN_CMAKE_TAG}.tar.gz"
    )
else()
    FetchContent_Declare(
        cann-cmake
        GIT_REPOSITORY https://gitcode.com/cann/cmake.git
        GIT_TAG        master
        GIT_SHALLOW    TRUE
    )
endif()
FetchContent_GetProperties(cann-cmake)
if(NOT cann-cmake_POPULATED)
    FetchContent_Populate(cann-cmake)
endif()
include("${cann-cmake_SOURCE_DIR}/function/prepare.cmake")