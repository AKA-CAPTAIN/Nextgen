find_package(PkgConfig REQUIRED)
pkg_check_modules(libarchive REQUIRED IMPORTED_TARGET libarchive)

add_executable(nextgen-check
    main.cpp
    ${CMAKE_SOURCE_DIR}/launcher/health/InstanceHealth.cpp
    ${CMAKE_SOURCE_DIR}/launcher/archive/ArchiveReader.cpp
)
target_include_directories(nextgen-check PRIVATE ${CMAKE_SOURCE_DIR}/launcher)
target_link_libraries(nextgen-check PRIVATE Qt${QT_VERSION_MAJOR}::Core PkgConfig::libarchive)
