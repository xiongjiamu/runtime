include(${CMAKE_CURRENT_SOURCE_DIR}/c_mmpa_headers.cmake)
 
#------------------------- install -------------------------
install_package(
    PACKAGE c_mmpa
    TARGETS c_mmpa_headers
    DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/inc/
    DESTINATION ${INSTALL_INCLUDE_DIR}/c_mmpa
)