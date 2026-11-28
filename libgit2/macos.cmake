# Keep iconv's headers and library from the same SDK. Mixing a system header
# with a Homebrew/GNU library selects incompatible iconv symbol names.
if(APPLE)
    set(ICONV_INCLUDE_DIR "${CMAKE_OSX_SYSROOT}/usr/include" CACHE PATH "" FORCE)
    set(iconv_lib "${CMAKE_OSX_SYSROOT}/usr/lib/libiconv.tbd" CACHE FILEPATH "" FORCE)
    # Zlib's include directory is also visible to libgit2's utility sources.
    # Keep it in the SDK so it cannot introduce another prefix's iconv.h.
    set(ZLIB_INCLUDE_DIR "${CMAKE_OSX_SYSROOT}/usr/include" CACHE PATH "" FORCE)
    foreach(variable ZLIB_LIBRARY ZLIB_LIBRARY_RELEASE ZLIB_LIBRARY_DEBUG)
        set(${variable} "${CMAKE_OSX_SYSROOT}/usr/lib/libz.tbd" CACHE FILEPATH "" FORCE)
    endforeach()
endif()
