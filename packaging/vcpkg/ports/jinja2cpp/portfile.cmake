vcpkg_from_github(
    OUT_SOURCE_PATH SOURCE_PATH
    REPO jinja2cpp/Jinja2Cpp
    REF "v${VERSION}"
    SHA512 00000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000
    HEAD_REF master
)

# The JSON bindings are header-only and always installed: their features only bring the JSON library
set(bigint none)
if("bigint-boost" IN_LIST FEATURES)
    set(bigint boost)
endif()

vcpkg_cmake_configure(
    SOURCE_PATH "${SOURCE_PATH}"
    OPTIONS
        -DJINJA2CPP_DEPS_MODE=external
        -DJINJA2CPP_BUILD_TESTS=OFF
        -DJINJA2CPP_STRICT_WARNINGS=OFF
        -DJINJA2CPP_WITH_BIGINT=${bigint}
)
vcpkg_cmake_install()
vcpkg_copy_pdbs()
vcpkg_cmake_config_fixup(PACKAGE_NAME jinja2cpp CONFIG_PATH lib/cmake/jinja2cpp)
vcpkg_fixup_pkgconfig()

file(REMOVE_RECURSE
    "${CURRENT_PACKAGES_DIR}/debug/include"
    "${CURRENT_PACKAGES_DIR}/debug/share"
)

vcpkg_install_copyright(FILE_LIST "${SOURCE_PATH}/LICENSE" "${SOURCE_PATH}/THIRD-PARTY-NOTICES.txt")
file(INSTALL "${CMAKE_CURRENT_LIST_DIR}/usage" DESTINATION "${CURRENT_PACKAGES_DIR}/share/${PORT}")
