#include <cgn>

// FreeImage 3.19.33
git("freeimage.git", x) {
    x.repo = "https://github.com/danoli3/FreeImage.git";
    x.commit_id = "716d94e2d7b04830c66c656926b2885c35309f75";
    x.dest_dir = "repo";
}

cmake("freeimage.cmake", x) {
    x.sources_dir = "repo";
    x.vars["CMAKE_JOB_POOLS"] = "build=4";
    x.vars["CMAKE_JOB_POOL_COMPILE"] = "build";
    x.vars["CMAKE_JOB_POOL_LINK"] = "build";

    // Build the shared library with the codecs vendored by
    // FreeImage.  In particular, do not let installed system libraries
    // silently change the resulting ABI or feature set.
    x.vars["BUILD_SHARED_LIBS"] = "ON";
    x.vars["FREEIMAGE_STATIC"] = "OFF";
    x.vars["FREEIMAGE_USE_SYSTEM_LIBS"] = "OFF";
    x.vars["BUILD_TESTS"] = "OFF";
    x.vars["CPP_STANDARD"] = "17";
    x.vars["BUILD_OPENEXR"] = "ON";
    x.vars["BUILD_JXR"] = "OFF";
    x.vars["BUILD_LIBHEIF"] = "OFF";
    x.vars["BUILD_LIBJXL"] = "OFF";
    x.vars["CMAKE_INSTALL_LIBDIR"] = "lib";

    if (x.cfg["os"] == "linux") {
        x.outputs = {
            "lib/libFreeImage.so",
            "lib/libFreeImage.so.3",
            "lib/libFreeImage.so.3.19.33",
        };
    }
    else if (x.cfg["os"] == "mac") {
        x.outputs = {
            "lib/libFreeImage.dylib",
            "lib/libFreeImage.3.dylib",
            "lib/libFreeImage.3.19.33.dylib",
        };
    }
}

static const std::string FREEIMAGE_ROOT = "repo/Source";

static void freeimage_common(cxx::CxxContext &x) {
    if (x.cfg["os"] != "linux" && x.cfg["os"] != "mac")
        throw std::runtime_error("native FreeImage targets support Linux and macOS only");

    x.include_dirs = {
        FREEIMAGE_ROOT,
        FREEIMAGE_ROOT + "/Metadata",
        FREEIMAGE_ROOT + "/FreeImageToolkit",
        FREEIMAGE_ROOT + "/LibJPEG",
        FREEIMAGE_ROOT + "/LibPNG",
        FREEIMAGE_ROOT + "/LibTIFF4",
        FREEIMAGE_ROOT + "/LibOpenJPEG",
        FREEIMAGE_ROOT + "/LibRawLite",
        FREEIMAGE_ROOT + "/LibRawLite/dcraw",
        FREEIMAGE_ROOT + "/LibRawLite/internal",
        FREEIMAGE_ROOT + "/LibRawLite/libraw",
        FREEIMAGE_ROOT + "/LibRawLite/src",
        FREEIMAGE_ROOT + "/LibWebP",
        FREEIMAGE_ROOT + "/LibWebP/src",
        FREEIMAGE_ROOT + "/OpenEXR",
        FREEIMAGE_ROOT + "/OpenEXR/Half",
        FREEIMAGE_ROOT + "/OpenEXR/Iex",
        FREEIMAGE_ROOT + "/OpenEXR/IlmImf",
        FREEIMAGE_ROOT + "/OpenEXR/IlmThread",
        FREEIMAGE_ROOT + "/OpenEXR/OpenEXRCore",
        FREEIMAGE_ROOT + "/OpenEXR/Zstd/lib",
        FREEIMAGE_ROOT + "/OpenEXR/OpenJPH",
        FREEIMAGE_ROOT + "/OpenEXR/OpenJPH/openjph",
        FREEIMAGE_ROOT + "/Imath",
        FREEIMAGE_ROOT + "/LibDeflate",
    };
    x.defines = {
        "DISABLE_PERF_MEASUREMENT",
        "OPJ_STATIC",
        "NO_LCMS",
        "NO_WINDOWS",
        "INCLUDE_LIB_TIFF4",
        "LIBRAW_NODLL",
        "USE_X3FTOOLS",
        "PNG_ARM_NEON_OPT=0",
        "ZSTD_DISABLE_ASM",
        "HAVE_UNISTD_H",
        "_GNU_SOURCE",
        "_FILE_OFFSET_BITS=64",
    };
}

// Codec archives need zlib's public headers while compiling, but should not
// each propagate another copy of the zlib archive.  The final FreeImage
// library below owns the actual link dependency.
static void freeimage_zlib_headers(cxx::CxxContext &x) {
    auto zlib =
        x.add_dep("@third_party//zlib:z_static", cxx::order_dep);
    auto *zlib_cxx = zlib.get<cxx::CxxInfo>(false);
    if (zlib_cxx == nullptr || zlib_cxx->include_dirs.empty())
        throw std::runtime_error("zlib target exports no public include directory");
    x.include_dirs += zlib_cxx->include_dirs;
}

cxx_static("_jpeg", x) {
    freeimage_common(x);
    x.srcs = {
        FREEIMAGE_ROOT + "/LibJPEG/jaricom.c",
        FREEIMAGE_ROOT + "/LibJPEG/jcapimin.c",
        FREEIMAGE_ROOT + "/LibJPEG/jcapistd.c",
        FREEIMAGE_ROOT + "/LibJPEG/jcarith.c",
        FREEIMAGE_ROOT + "/LibJPEG/jccoefct.c",
        FREEIMAGE_ROOT + "/LibJPEG/jccolor.c",
        FREEIMAGE_ROOT + "/LibJPEG/jcdctmgr.c",
        FREEIMAGE_ROOT + "/LibJPEG/jchuff.c",
        FREEIMAGE_ROOT + "/LibJPEG/jcinit.c",
        FREEIMAGE_ROOT + "/LibJPEG/jcmainct.c",
        FREEIMAGE_ROOT + "/LibJPEG/jcmarker.c",
        FREEIMAGE_ROOT + "/LibJPEG/jcmaster.c",
        FREEIMAGE_ROOT + "/LibJPEG/jcomapi.c",
        FREEIMAGE_ROOT + "/LibJPEG/jcparam.c",
        FREEIMAGE_ROOT + "/LibJPEG/jcprepct.c",
        FREEIMAGE_ROOT + "/LibJPEG/jcsample.c",
        FREEIMAGE_ROOT + "/LibJPEG/jctrans.c",
        FREEIMAGE_ROOT + "/LibJPEG/jdapimin.c",
        FREEIMAGE_ROOT + "/LibJPEG/jdapistd.c",
        FREEIMAGE_ROOT + "/LibJPEG/jdarith.c",
        FREEIMAGE_ROOT + "/LibJPEG/jdatadst.c",
        FREEIMAGE_ROOT + "/LibJPEG/jdatasrc.c",
        FREEIMAGE_ROOT + "/LibJPEG/jdcoefct.c",
        FREEIMAGE_ROOT + "/LibJPEG/jdcolor.c",
        FREEIMAGE_ROOT + "/LibJPEG/jddctmgr.c",
        FREEIMAGE_ROOT + "/LibJPEG/jdhuff.c",
        FREEIMAGE_ROOT + "/LibJPEG/jdinput.c",
        FREEIMAGE_ROOT + "/LibJPEG/jdmainct.c",
        FREEIMAGE_ROOT + "/LibJPEG/jdmarker.c",
        FREEIMAGE_ROOT + "/LibJPEG/jdmaster.c",
        FREEIMAGE_ROOT + "/LibJPEG/jdmerge.c",
        FREEIMAGE_ROOT + "/LibJPEG/jdpostct.c",
        FREEIMAGE_ROOT + "/LibJPEG/jdsample.c",
        FREEIMAGE_ROOT + "/LibJPEG/jdtrans.c",
        FREEIMAGE_ROOT + "/LibJPEG/jerror.c",
        FREEIMAGE_ROOT + "/LibJPEG/jfdctflt.c",
        FREEIMAGE_ROOT + "/LibJPEG/jfdctfst.c",
        FREEIMAGE_ROOT + "/LibJPEG/jfdctint.c",
        FREEIMAGE_ROOT + "/LibJPEG/jidctflt.c",
        FREEIMAGE_ROOT + "/LibJPEG/jidctfst.c",
        FREEIMAGE_ROOT + "/LibJPEG/jidctint.c",
        FREEIMAGE_ROOT + "/LibJPEG/jmemmgr.c",
        FREEIMAGE_ROOT + "/LibJPEG/jmemnobs.c",
        FREEIMAGE_ROOT + "/LibJPEG/jquant1.c",
        FREEIMAGE_ROOT + "/LibJPEG/jquant2.c",
        FREEIMAGE_ROOT + "/LibJPEG/jutils.c",
        FREEIMAGE_ROOT + "/LibJPEG/transupp.c",
    };
}

cxx_static("_png", x) {
    freeimage_common(x);
    freeimage_zlib_headers(x);
    x.srcs = {
        FREEIMAGE_ROOT + "/LibPNG/png.c",
        FREEIMAGE_ROOT + "/LibPNG/pngerror.c",
        FREEIMAGE_ROOT + "/LibPNG/pngget.c",
        FREEIMAGE_ROOT + "/LibPNG/pngmem.c",
        FREEIMAGE_ROOT + "/LibPNG/pngpread.c",
        FREEIMAGE_ROOT + "/LibPNG/pngread.c",
        FREEIMAGE_ROOT + "/LibPNG/pngrio.c",
        FREEIMAGE_ROOT + "/LibPNG/pngrtran.c",
        FREEIMAGE_ROOT + "/LibPNG/pngrutil.c",
        FREEIMAGE_ROOT + "/LibPNG/pngset.c",
        FREEIMAGE_ROOT + "/LibPNG/pngtrans.c",
        FREEIMAGE_ROOT + "/LibPNG/pngwio.c",
        FREEIMAGE_ROOT + "/LibPNG/pngwrite.c",
        FREEIMAGE_ROOT + "/LibPNG/pngwtran.c",
        FREEIMAGE_ROOT + "/LibPNG/pngwutil.c",
    };
}

cxx_static("_tiff", x) {
    freeimage_common(x);
    freeimage_zlib_headers(x);
    x.srcs = {
        FREEIMAGE_ROOT + "/LibTIFF4/tif_error.c",
        FREEIMAGE_ROOT + "/LibTIFF4/tif_aux.c",
        FREEIMAGE_ROOT + "/LibTIFF4/tif_close.c",
        FREEIMAGE_ROOT + "/LibTIFF4/tif_codec.c",
        FREEIMAGE_ROOT + "/LibTIFF4/tif_color.c",
        FREEIMAGE_ROOT + "/LibTIFF4/tif_compress.c",
        FREEIMAGE_ROOT + "/LibTIFF4/tif_dir.c",
        FREEIMAGE_ROOT + "/LibTIFF4/tif_dirinfo.c",
        FREEIMAGE_ROOT + "/LibTIFF4/tif_dirread.c",
        FREEIMAGE_ROOT + "/LibTIFF4/tif_dirwrite.c",
        FREEIMAGE_ROOT + "/LibTIFF4/tif_dumpmode.c",
        FREEIMAGE_ROOT + "/LibTIFF4/tif_extension.c",
        FREEIMAGE_ROOT + "/LibTIFF4/tif_fax3.c",
        FREEIMAGE_ROOT + "/LibTIFF4/tif_fax3sm.c",
        FREEIMAGE_ROOT + "/LibTIFF4/tif_flush.c",
        FREEIMAGE_ROOT + "/LibTIFF4/tif_getimage.c",
        FREEIMAGE_ROOT + "/LibTIFF4/tif_hash_set.c",
        FREEIMAGE_ROOT + "/LibTIFF4/tif_jbig.c",
        FREEIMAGE_ROOT + "/LibTIFF4/tif_jpeg.c",
        FREEIMAGE_ROOT + "/LibTIFF4/tif_jpeg_12.c",
        FREEIMAGE_ROOT + "/LibTIFF4/tif_lerc.c",
        FREEIMAGE_ROOT + "/LibTIFF4/tif_luv.c",
        FREEIMAGE_ROOT + "/LibTIFF4/tif_lzw.c",
        FREEIMAGE_ROOT + "/LibTIFF4/tif_next.c",
        FREEIMAGE_ROOT + "/LibTIFF4/tif_ojpeg.c",
        FREEIMAGE_ROOT + "/LibTIFF4/tif_open.c",
        FREEIMAGE_ROOT + "/LibTIFF4/tif_packbits.c",
        FREEIMAGE_ROOT + "/LibTIFF4/tif_pixarlog.c",
        FREEIMAGE_ROOT + "/LibTIFF4/tif_predict.c",
        FREEIMAGE_ROOT + "/LibTIFF4/tif_print.c",
        FREEIMAGE_ROOT + "/LibTIFF4/tif_read.c",
        FREEIMAGE_ROOT + "/LibTIFF4/tif_strip.c",
        FREEIMAGE_ROOT + "/LibTIFF4/tif_swab.c",
        FREEIMAGE_ROOT + "/LibTIFF4/tif_thunder.c",
        FREEIMAGE_ROOT + "/LibTIFF4/tif_tile.c",
        FREEIMAGE_ROOT + "/LibTIFF4/tif_version.c",
        FREEIMAGE_ROOT + "/LibTIFF4/tif_warning.c",
        FREEIMAGE_ROOT + "/LibTIFF4/tif_webp.c",
        FREEIMAGE_ROOT + "/LibTIFF4/tif_write.c",
        FREEIMAGE_ROOT + "/LibTIFF4/tif_zip.c",
        FREEIMAGE_ROOT + "/LibTIFF4/tif_zstd.c",
    };
}

cxx_static("_openjpeg", x) {
    freeimage_common(x);
    x.srcs = {
        FREEIMAGE_ROOT + "/LibOpenJPEG/bio.c",
        FREEIMAGE_ROOT + "/LibOpenJPEG/cio.c",
        FREEIMAGE_ROOT + "/LibOpenJPEG/dwt.c",
        FREEIMAGE_ROOT + "/LibOpenJPEG/event.c",
        FREEIMAGE_ROOT + "/LibOpenJPEG/function_list.c",
        FREEIMAGE_ROOT + "/LibOpenJPEG/ht_dec.c",
        FREEIMAGE_ROOT + "/LibOpenJPEG/image.c",
        FREEIMAGE_ROOT + "/LibOpenJPEG/invert.c",
        FREEIMAGE_ROOT + "/LibOpenJPEG/j2k.c",
        FREEIMAGE_ROOT + "/LibOpenJPEG/jp2.c",
        FREEIMAGE_ROOT + "/LibOpenJPEG/mct.c",
        FREEIMAGE_ROOT + "/LibOpenJPEG/mqc.c",
        FREEIMAGE_ROOT + "/LibOpenJPEG/openjpeg.c",
        FREEIMAGE_ROOT + "/LibOpenJPEG/opj_clock.c",
        FREEIMAGE_ROOT + "/LibOpenJPEG/opj_malloc.c",
        FREEIMAGE_ROOT + "/LibOpenJPEG/pi.c",
        FREEIMAGE_ROOT + "/LibOpenJPEG/sparse_array.c",
        FREEIMAGE_ROOT + "/LibOpenJPEG/t1.c",
        FREEIMAGE_ROOT + "/LibOpenJPEG/t2.c",
        FREEIMAGE_ROOT + "/LibOpenJPEG/tcd.c",
        FREEIMAGE_ROOT + "/LibOpenJPEG/tgt.c",
        FREEIMAGE_ROOT + "/LibOpenJPEG/thread.c",
    };
}

cxx_static("_raw", x) {
    freeimage_common(x);
    freeimage_zlib_headers(x);
    x.srcs = {
        FREEIMAGE_ROOT + "/LibRawLite/src/decoders/*.cpp",
        FREEIMAGE_ROOT + "/LibRawLite/src/decompressors/*.cpp",
        FREEIMAGE_ROOT + "/LibRawLite/src/demosaic/*.cpp",
        FREEIMAGE_ROOT + "/LibRawLite/src/integration/*.cpp",
        FREEIMAGE_ROOT + "/LibRawLite/src/metadata/*.cpp",
        FREEIMAGE_ROOT + "/LibRawLite/src/tables/*.cpp",
        FREEIMAGE_ROOT + "/LibRawLite/src/utils/*.cpp",
        FREEIMAGE_ROOT + "/LibRawLite/src/x3f/*.cpp",
        FREEIMAGE_ROOT + "/LibRawLite/src/libraw_c_api.cpp",
        FREEIMAGE_ROOT + "/LibRawLite/src/libraw_datastream.cpp",
        FREEIMAGE_ROOT + "/LibRawLite/src/postprocessing/aspect_ratio.cpp",
        FREEIMAGE_ROOT + "/LibRawLite/src/postprocessing/dcraw_process.cpp",
        FREEIMAGE_ROOT + "/LibRawLite/src/postprocessing/mem_image.cpp",
        FREEIMAGE_ROOT + "/LibRawLite/src/postprocessing/postprocessing_aux.cpp",
        FREEIMAGE_ROOT + "/LibRawLite/src/postprocessing/postprocessing_utils.cpp",
        FREEIMAGE_ROOT + "/LibRawLite/src/postprocessing/postprocessing_utils_dcrdefs.cpp",
        FREEIMAGE_ROOT + "/LibRawLite/src/preprocessing/ext_preprocess.cpp",
        FREEIMAGE_ROOT + "/LibRawLite/src/preprocessing/raw2image.cpp",
        FREEIMAGE_ROOT + "/LibRawLite/src/preprocessing/subtract_black.cpp",
        FREEIMAGE_ROOT + "/LibRawLite/src/write/apply_profile.cpp",
        FREEIMAGE_ROOT + "/LibRawLite/src/write/file_write.cpp",
        FREEIMAGE_ROOT + "/LibRawLite/src/write/tiff_writer.cpp",
    };
}

cxx_static("_webp", x) {
    freeimage_common(x);
    x.srcs = {
        FREEIMAGE_ROOT + "/LibWebP/src/**.c",
        FREEIMAGE_ROOT + "/LibWebP/sharpyuv/*.c",
    };
}

cxx_static("_openexr", x) {
    freeimage_common(x);
    x.srcs = {
        FREEIMAGE_ROOT + "/Imath/*.cpp",
        FREEIMAGE_ROOT + "/LibDeflate/lib/**.c",
        FREEIMAGE_ROOT + "/OpenEXR/Half/*.cpp",
        FREEIMAGE_ROOT + "/OpenEXR/Iex/*.cpp",
        FREEIMAGE_ROOT + "/OpenEXR/IlmImf/Imf*.cpp",
        FREEIMAGE_ROOT + "/OpenEXR/IlmThread/*.cpp",
        FREEIMAGE_ROOT + "/OpenEXR/OpenEXRCore/*.c",
        FREEIMAGE_ROOT + "/OpenEXR/OpenEXRCore/internal_ht.cpp",
        FREEIMAGE_ROOT + "/OpenEXR/OpenEXRCore/internal_ht_common.cpp",
        FREEIMAGE_ROOT + "/OpenEXR/Zstd/lib/**.c",

        // Generic OpenJPH implementation.  Architecture-specialized files
        // are deliberately omitted; runtime dispatch can be added later as
        // separate source targets with the required per-file ISA flags.
        FREEIMAGE_ROOT + "/OpenEXR/OpenJPH/codestream/ojph_codeblock.cpp",
        FREEIMAGE_ROOT + "/OpenEXR/OpenJPH/codestream/ojph_codeblock_fun.cpp",
        FREEIMAGE_ROOT + "/OpenEXR/OpenJPH/codestream/ojph_codestream.cpp",
        FREEIMAGE_ROOT + "/OpenEXR/OpenJPH/codestream/ojph_codestream_gen.cpp",
        FREEIMAGE_ROOT + "/OpenEXR/OpenJPH/codestream/ojph_codestream_local.cpp",
        FREEIMAGE_ROOT + "/OpenEXR/OpenJPH/codestream/ojph_params.cpp",
        FREEIMAGE_ROOT + "/OpenEXR/OpenJPH/codestream/ojph_precinct.cpp",
        FREEIMAGE_ROOT + "/OpenEXR/OpenJPH/codestream/ojph_resolution.cpp",
        FREEIMAGE_ROOT + "/OpenEXR/OpenJPH/codestream/ojph_subband.cpp",
        FREEIMAGE_ROOT + "/OpenEXR/OpenJPH/codestream/ojph_tile.cpp",
        FREEIMAGE_ROOT + "/OpenEXR/OpenJPH/codestream/ojph_tile_comp.cpp",
        FREEIMAGE_ROOT + "/OpenEXR/OpenJPH/coding/ojph_block_common.cpp",
        FREEIMAGE_ROOT + "/OpenEXR/OpenJPH/coding/ojph_block_decoder32.cpp",
        FREEIMAGE_ROOT + "/OpenEXR/OpenJPH/coding/ojph_block_decoder64.cpp",
        FREEIMAGE_ROOT + "/OpenEXR/OpenJPH/coding/ojph_block_encoder.cpp",
        FREEIMAGE_ROOT + "/OpenEXR/OpenJPH/others/ojph_arch.cpp",
        FREEIMAGE_ROOT + "/OpenEXR/OpenJPH/others/ojph_file.cpp",
        FREEIMAGE_ROOT + "/OpenEXR/OpenJPH/others/ojph_mem.cpp",
        FREEIMAGE_ROOT + "/OpenEXR/OpenJPH/others/ojph_mem_c.c",
        FREEIMAGE_ROOT + "/OpenEXR/OpenJPH/others/ojph_message.cpp",
        FREEIMAGE_ROOT + "/OpenEXR/OpenJPH/transform/ojph_colour.cpp",
        FREEIMAGE_ROOT + "/OpenEXR/OpenJPH/transform/ojph_transform.cpp",
    };
}

static void freeimage_library(cxx::CxxContext &x, bool is_static) {
    freeimage_common(x);
    x.pub.include_dirs = {FREEIMAGE_ROOT};
    x.pub.defines = {"DISABLE_PERF_MEASUREMENT"};
    x.srcs = {
        FREEIMAGE_ROOT + "/FreeImage/*.c",
        FREEIMAGE_ROOT + "/FreeImage/*.cpp",
        FREEIMAGE_ROOT + "/Metadata/*.cpp",
        FREEIMAGE_ROOT + "/FreeImageToolkit/*.cpp",
    };
    x.defines += {
        "FREEIMAGE_SYSTEM_ZLIB",
        "INCLUDE_LIB_OPENEXR",
        "INCLUDE_LIB_RAW",
        "INCLUDE_LIB_WEBP",
    };
    if (is_static)
        x.pub.defines += {"FREEIMAGE_LIB"};

    const cxx::DepType dep_type =
        (is_static ? cxx::inherit : cxx::private_dep);
    x.add_dep(":_jpeg", dep_type);
    x.add_dep(":_png", dep_type);
    x.add_dep(":_tiff", dep_type);
    x.add_dep("@third_party//zlib:z_static", dep_type);
    x.add_dep(":_openjpeg", dep_type);
    x.add_dep(":_raw", dep_type);
    x.add_dep(":_webp", dep_type);
    x.add_dep(":_openexr", dep_type);
}

cxx_static("freeimage_static", x) {
    freeimage_library(x, true);
    x.perferred_binary_name = "libFreeImage.a";
}

cxx_shared("freeimage_shared", x) {
    freeimage_library(x, false);
    // Clang intentionally leaves sanitizer runtime references in DSOs for
    // the final executable to provide. --no-undefined rejects that valid
    // sanitizer linkage model.
    if (x.cfg["os"] == "linux" &&
        x.cfg["cxx_asan"] == "" && x.cfg["cxx_ubsan"] == "" &&
        x.cfg["cxx_tsan"] == "" && x.cfg["cxx_msan"] == "" &&
        x.cfg["cxx_lsan"] == "") {
        x.ldflags += {"-Wl,--no-undefined"};
    }
    x.perferred_binary_name =
        (x.cfg["os"] == "mac" ? "libFreeImage.dylib" : "libFreeImage.so");
}

alias("freeimage", x) {
    x.actual_label = ":freeimage_shared";
}
