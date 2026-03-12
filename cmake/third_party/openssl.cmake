# -----------------------------------------------------------------------------------------------------------
# Copyright (c) 2025 Huawei Technologies Co., Ltd.
# This program is free software, you can redistribute it and/or modify it under the terms and conditions of
# CANN Open Software License Agreement Version 2.0 (the "License").
# Please refer to the License for details. You may not use this file except in compliance with the License.
# THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
# INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
# See LICENSE in the root of the software repository for the full text of the License.
# -----------------------------------------------------------------------------------------------------------
if (BUILD_WITH_INSTALLED_DEPENDENCY_CANN_PKG)
    include(ExternalProject)
    include(FindPackageHandleStandardArgs)


    # 1. 变量初始化
    set(OPENSSL_VERSION "3.0.9")
    set(OPENSSL_FILE "openssl-openssl-${OPENSSL_VERSION}.tar.gz")
    set(OPENSSL_URL "https://gitcode.com/cann-src-third-party/openssl/releases/download/openssl-${OPENSSL_VERSION}/${OPENSSL_FILE}")

    # 设置路径（支持离线环境）
    set(OPENSSL_INSTALL_PATH "${CANN_3RD_LIB_PATH}/openssl-${PRODUCT_SIDE}")
    set(OPENSSL_SRC_PATH "${PROJECT_SOURCE_DIR}/build/third_party/openssl-${PRODUCT_SIDE}")
    set(OPENSSL_PKG_PATH "${CANN_3RD_LIB_PATH}/${OPENSSL_FILE}")

    # 2. 自动架构与工具链判断
    if(CMAKE_SYSTEM_PROCESSOR STREQUAL "x86_64")
        set(OPENSSL_PLATFORM linux-x86_64)
        set(OPENSSL_INSTALL_LIBPATH "lib64")
    else()
        set(OPENSSL_PLATFORM linux-aarch64)
        set(OPENSSL_INSTALL_LIBPATH "lib")
    endif()

    # 统一编译器设置
    set(OPENSSL_CC "${CMAKE_C_COMPILER}")
    set(OPENSSL_CXX "${CMAKE_CXX_COMPILER}")
    if(CCACHE_PROGRAM)
        set(OPENSSL_CC "${CCACHE_PROGRAM} ${CMAKE_C_COMPILER}")
        set(OPENSSL_CXX "${CCACHE_PROGRAM} ${CMAKE_CXX_COMPILER}")
    endif()

    # 3. 检查库是否已存在 (避免重复编译)
    find_library(CRYPTO_STATIC_LIBRARY NAMES libcrypto.a PATHS "${OPENSSL_INSTALL_PATH}/${OPENSSL_INSTALL_LIBPATH}" NO_DEFAULT_PATH)
    find_library(SSL_STATIC_LIBRARY NAMES libssl.a PATHS "${OPENSSL_INSTALL_PATH}/${OPENSSL_INSTALL_LIBPATH}" NO_DEFAULT_PATH)

    if(CRYPTO_STATIC_LIBRARY AND SSL_STATIC_LIBRARY AND NOT FORCE_REBUILD_CANN_3RD)
        message(STATUS "[ThirdParty] OpenSSL found at ${OPENSSL_INSTALL_PATH}, skipping build.")
        set(openssl_FOUND TRUE)
    else()
        set(openssl_FOUND FALSE)
        # 确定源文件来源
        if(EXISTS ${OPENSSL_PKG_PATH})
            set(OPENSSL_PROJECT_URL ${OPENSSL_PKG_PATH})
        elseif(EXISTS "${CANN_3RD_LIB_PATH}/openssl")
            file(COPY "${CANN_3RD_LIB_PATH}/openssl/" DESTINATION ${OPENSSL_SRC_PATH})
            set(OPENSSL_PROJECT_URL "")
        else()
            set(OPENSSL_PROJECT_URL ${OPENSSL_URL})
        endif()

        # 配置编译命令
        find_program(PERL_PATH perl REQUIRED)
        set(OPENSSL_OPTIONS "-fstack-protector-all -D_FORTIFY_SOURCE=2 -O2 -Wl,-z,relro,-z,now,-z,noexecstack -Wl,--build-id=none -s")
        
        set(OPENSSL_CONFIGURE_COMMAND 
            unset CROSS_COMPILE && 
            export NO_OSSL_RENAME_VERSION=1 &&
            ${PERL_PATH} <SOURCE_DIR>/Configure ${OPENSSL_PLATFORM} 
            no-asm enable-shared threads enable-ssl3-method no-tests
            ${OPENSSL_OPTIONS}
            --prefix=${OPENSSL_INSTALL_PATH}
            CC=${OPENSSL_CC} CXX=${OPENSSL_CXX}
        )

        ExternalProject_Add(third_party_openssl
            URL ${OPENSSL_PROJECT_URL}
            URL_HASH SHA256=2eec31f2ac0e126ff68d8107891ef534159c4fcfb095365d4cd4dc57d82616ee
            DOWNLOAD_DIR ${CANN_3RD_LIB_PATH}
            SOURCE_DIR ${OPENSSL_SRC_PATH}
            CONFIGURE_COMMAND ${OPENSSL_CONFIGURE_COMMAND}
            BUILD_COMMAND $(MAKE)
            INSTALL_COMMAND $(MAKE) install_dev
            BUILD_IN_SOURCE TRUE
        )
    endif()

    # 4. 创建全局静态库目标
    foreach(lib crypto ssl)
        add_library(${lib}_static STATIC IMPORTED GLOBAL)
        set_target_properties(${lib}_static PROPERTIES
            IMPORTED_LOCATION "${OPENSSL_INSTALL_PATH}/${OPENSSL_INSTALL_LIBPATH}/lib${lib}.a"
            INTERFACE_INCLUDE_DIRECTORIES "${OPENSSL_INSTALL_PATH}/include"
        )
        if(TARGET third_party_openssl)
            add_dependencies(${lib}_static third_party_openssl)
        endif()
    endforeach()
endif()