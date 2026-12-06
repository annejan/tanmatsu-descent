# PhysicsFS (https://icculus.org/physfs/) as an ESP-IDF component.
#
# The sources come unmodified from the physfs/ submodule. PhysicsFS does not
# know ESP-IDF, so it is built as a generic Unix (__unix__) with its POSIX
# file backend, and physfs_platform_tanmatsu.c stands in for
# physfs_platform_unix.c (no CD-ROMs, no /proc, no user database).

set(P ${CMAKE_CURRENT_LIST_DIR}/physfs/src)

idf_component_register(
    SRCS
        ${P}/physfs.c
        ${P}/physfs_byteorder.c
        ${P}/physfs_unicode.c
        ${P}/physfs_platform_posix.c
        ${P}/physfs_archiver_dir.c
        ${P}/physfs_archiver_unpacked.c
        ${P}/physfs_archiver_hog.c
        ${P}/physfs_archiver_mvl.c
        ${P}/physfs_archiver_zip.c
        physfs_platform_tanmatsu.c
    INCLUDE_DIRS physfs/src
)

target_compile_definitions(${COMPONENT_LIB} PRIVATE
    __unix__=1
    PHYSFS_NO_CDROM_SUPPORT=1
    # Descent's archives: HOG (D1, D2), MVL (D2 movies) and ZIP (add-ons)
    PHYSFS_SUPPORTS_DEFAULT=0
    PHYSFS_SUPPORTS_HOG=1
    PHYSFS_SUPPORTS_MVL=1
    PHYSFS_SUPPORTS_ZIP=1
)
target_compile_options(${COMPONENT_LIB} PRIVATE -w)
# See physfs_tanmatsu_thread_self() in physfs_platform_tanmatsu.c
set_property(SOURCE ${P}/physfs_platform_posix.c APPEND PROPERTY COMPILE_DEFINITIONS
    pthread_self=physfs_tanmatsu_thread_self)
