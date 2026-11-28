#include "cgn"
#include <initializer_list>
#include <vector>

// OCCT 8.0.2
git("opencascade.git", x) {
    x.repo = "https://github.com/Open-Cascade-SAS/OCCT.git";
    x.commit_id = "83f9abe9477af36e4ca218e1468068aed052779f";
    x.dest_dir = "repo";
}

cmake("opencascade.cmake", x) {
    x.sources_dir = "repo";
    x.vars["CMAKE_JOB_POOLS"] = "build=4";
    x.vars["CMAKE_JOB_POOL_COMPILE"] = "build";
    x.vars["CMAKE_JOB_POOL_LINK"] = "build";

    // Produce a self-contained OCCT SDK.  Optional integrations are disabled
    // so a build does not depend on host packages discovered by CMake.  The
    // Draw module is the Tcl/Tk-based test and scripting application; the six
    // library modules remain enabled.
    x.vars["BUILD_LIBRARY_TYPE"] = "Shared";
    x.vars["BUILD_CPP_STANDARD"] = "C++17";
    x.vars["CMAKE_BUILD_TYPE"] =
        (x.cfg["optimization"] == "debug" ? "Debug" : "Release");
    x.vars["BUILD_MODULE_Draw"] = "OFF";
    x.vars["BUILD_USE_PCH"] = "OFF";
    x.vars["BUILD_RESOURCES"] = "OFF";
    x.vars["INSTALL_TEST_CASES"] = "OFF";
    x.vars["BUILD_DOC_Overview"] = "OFF";
    x.vars["INSTALL_DOC_Overview"] = "OFF";

    x.vars["USE_TK"] = "OFF";
    x.vars["USE_FREETYPE"] = "OFF";
    x.vars["USE_XLIB"] = "OFF";
    x.vars["USE_OPENGL"] = "OFF";
    x.vars["USE_GLES2"] = "OFF";
    x.vars["USE_FREEIMAGE"] = "OFF";
    x.vars["USE_FFMPEG"] = "OFF";
    x.vars["USE_OPENVR"] = "OFF";
    x.vars["USE_RAPIDJSON"] = "OFF";
    x.vars["USE_DRACO"] = "OFF";
    x.vars["USE_TBB"] = "OFF";
    x.vars["USE_EIGEN"] = "OFF";
    x.vars["USE_VTK"] = "OFF";

    x.vars["INSTALL_DIR_LAYOUT"] = "Unix";
    x.vars["INSTALL_DIR_LIB"] = "lib";
    // The CMake adapter exports <install>/include to dependents.
    x.vars["INSTALL_DIR_INCLUDE"] = "include";
    x.vars["INSTALL_DIR_CMAKE"] = "lib/cmake/opencascade";
    x.vars["CMAKE_EXPORT_NO_PACKAGE_REGISTRY"] = "ON";

    if (x.cfg["os"] == "linux" || x.cfg["os"] == "mac") {
        static const std::vector<std::string> libraries = {
            // FoundationClasses
            "TKernel", "TKMath",
            // ModelingData
            "TKG2d", "TKG3d", "TKGeomBase", "TKBRep",
            // ModelingAlgorithms
            "TKGeomAlgo", "TKTopAlgo", "TKPrim", "TKBO", "TKBool",
            "TKHLR", "TKHelix", "TKFillet", "TKOffset", "TKFeat",
            "TKMesh", "TKXMesh", "TKShHealing", "TKExpress",
            // Visualization (headless)
            "TKService", "TKV3d", "TKMeshVS",
            // ApplicationFramework
            "TKCDF", "TKLCAF", "TKCAF", "TKBinL", "TKXmlL", "TKBin",
            "TKXml", "TKStdL", "TKStd", "TKTObj", "TKBinTObj",
            "TKXmlTObj", "TKVCAF",
            // DataExchange (RapidJSON-dependent GLTF is disabled)
            "TKDE", "TKXSBase", "TKDESTEP", "TKDEIGES", "TKDESTL",
            "TKDEVRML", "TKDECascade", "TKDEOBJ", "TKDEPLY", "TKXCAF",
            "TKXmlXCAF", "TKBinXCAF", "TKRWMesh",
        };

        const std::string libdir =
            (x.cfg["os"] == "linux" && x.cfg["optimization"] == "debug"
                ? "libd/" : "lib/");
        for (const auto &library : libraries) {
            if (x.cfg["os"] == "mac") {
                const std::string base = libdir + "lib" + library;
                x.outputs.push_back(base + ".dylib");
                x.outputs.push_back(base + ".8.0.dylib");
                x.outputs.push_back(base + ".8.0.2.dylib");
                continue;
            }
            const std::string base = libdir + "lib" + library + ".so";
            x.outputs.push_back(base);
            x.outputs.push_back(base + ".8.0");
            x.outputs.push_back(base + ".8.0.2");
        }
    }
}

// OCCT installs its public headers into one flat include directory.  Keeping
// that layout is important because the sources use includes such as
// <Standard.hxx> even though the repository stores the file below a package
// directory.
copy_files("_headers", x) {
    x.flat_copy_on_build(
        {
            cgn::make_path_base_script("repo/src/**.hxx"),
            cgn::make_path_base_script("repo/src/**.lxx"),
            cgn::make_path_base_script("repo/src/**.pxx"),
            cgn::make_path_base_script("repo/src/**.gxx"),
            cgn::make_path_base_script("repo/src/**.h"),
            cgn::make_path_base_script("repo/src/**.inc"),
            cgn::make_path_base_script("cgn_include/Standard_Version.hxx"),
        },
        {
            cgn::make_path_base_script("repo/src/*/*/GTests/**"),
        },
        cgn::make_path_base_out("include")
    );
    x.ninja_build_trigger = {cgn::make_path_base_out("include")};
    x.analysis_outputs = {cgn::make_path_base_out("include")};
}

static void occt_shared_library(
    cxx::CxxContext &x,
    std::initializer_list<const char *> dependencies
) {
    if (x.cfg["os"] != "linux" && x.cfg["os"] != "mac")
        throw std::runtime_error("native OCCT targets support Linux and macOS only");

    const auto headers = x.add_dep(":_headers", cxx::order_dep);
    if (headers.outputs.empty())
        throw std::runtime_error("OCCT header staging target has no output");
    const auto include_dir = cgn::make_path_base_working(headers.outputs[0]);
    x.include_dirs = {include_dir};
    x.pub.include_dirs = {include_dir};

    x.defines = {"OCC_CONVERT_SIGNALS", x.name + "_EXPORTS"};
    if (x.cfg["optimization"] != "debug")
        x.defines += {"No_Exception"};
    // On Unix OCCT's Standard_EXPORT is intentionally empty and relies on
    // normal ELF visibility.  Override CGN's hidden/whole-program defaults so
    // toolkit APIs remain available to the other shared libraries.
    x.cflags += {"-fvisibility=default"};
    if (x.cfg["os"] == "linux") {
        x.cflags += {"-fno-whole-program"};
        x.ldflags += {"-ldl", "-Wl,--no-as-needed"};
    }
    if (x.cfg["os"] == "linux" &&
        x.cfg["cxx_asan"] == "" && x.cfg["cxx_ubsan"] == "" &&
        x.cfg["cxx_tsan"] == "" && x.cfg["cxx_msan"] == "" &&
        x.cfg["cxx_lsan"] == "") {
        x.ldflags += {"-Wl,--no-undefined"};
    }
    x.perferred_binary_name = "lib" + x.name +
        (x.cfg["os"] == "mac" ? ".dylib" : ".so");

    // A toolkit directory contains its production packages plus an optional
    // GTests directory.  Resolve the recursive source patterns here so tests
    // cannot leak into the library target.
    const std::string source_prefix =
        "@third_party/opencascade/repo/src/*/" + x.name + "/";
    for (const char *extension : {"cxx", "cpp", "c", "mm"}) {
        if (std::string(extension) == "mm" && x.cfg["os"] != "mac")
            continue;
        for (const auto &source :
             api.file_glob(source_prefix + "**." + extension)) {
            if (source.find("/GTests/") == std::string::npos)
                x.srcs.push_back(cgn::make_path_base_working(source));
        }
    }
    if (x.cfg["os"] == "mac" && x.name == "TKService")
        x.ldflags += {"-framework", "Cocoa", "-framework", "IOKit"};

    // Link the toolkit files explicitly.  The current cxx dependency merger
    // destructively consumes LinkAndRunInfo, so a toolkit used by more than
    // one peer can otherwise disappear from later link commands.  Order deps
    // preserve the graph while explicit inputs give every OCCT library its
    // complete EXTERNLIB set.
    for (const char *dependency : dependencies) {
        const auto dep =
            x.add_dep(std::string(":") + dependency, cxx::order_dep);
        if (dep.outputs.empty())
            throw std::runtime_error(
                std::string("OCCT dependency has no output: ") + dependency
            );
        x.ldflags += {dep.outputs[0]};
    }
    if (x.cfg["os"] == "linux")
        x.ldflags += {"-Wl,--as-needed"};
}

#define OCCT_SHARED(name, ...) \
    cxx_shared(#name, x) { occt_shared_library(x, {__VA_ARGS__}); }

// FoundationClasses
OCCT_SHARED(TKernel)
OCCT_SHARED(TKMath, "TKernel")

// ModelingData
OCCT_SHARED(TKG2d, "TKernel", "TKMath")
OCCT_SHARED(TKG3d, "TKMath", "TKernel", "TKG2d")
OCCT_SHARED(TKGeomBase, "TKernel", "TKMath", "TKG2d", "TKG3d")
OCCT_SHARED(TKBRep, "TKMath", "TKernel", "TKG2d", "TKG3d", "TKGeomBase")

// ModelingAlgorithms
OCCT_SHARED(TKGeomAlgo, "TKernel", "TKMath", "TKG3d", "TKG2d", "TKGeomBase", "TKBRep")
OCCT_SHARED(TKTopAlgo, "TKMath", "TKernel", "TKG2d", "TKG3d", "TKGeomBase", "TKBRep", "TKGeomAlgo")
OCCT_SHARED(TKPrim, "TKBRep", "TKernel", "TKMath", "TKG2d", "TKGeomBase", "TKG3d", "TKTopAlgo")
OCCT_SHARED(TKBO, "TKBRep", "TKTopAlgo", "TKMath", "TKernel", "TKG2d", "TKG3d", "TKGeomAlgo", "TKGeomBase", "TKPrim", "TKShHealing")
OCCT_SHARED(TKBool, "TKBRep", "TKTopAlgo", "TKMath", "TKernel", "TKPrim", "TKG2d", "TKG3d", "TKShHealing", "TKGeomBase", "TKGeomAlgo", "TKBO")
OCCT_SHARED(TKHLR, "TKBRep", "TKernel", "TKMath", "TKGeomBase", "TKG2d", "TKG3d", "TKGeomAlgo", "TKTopAlgo")
OCCT_SHARED(TKHelix, "TKBRep", "TKernel", "TKMath", "TKGeomBase", "TKG2d", "TKG3d", "TKGeomAlgo", "TKTopAlgo")
OCCT_SHARED(TKFillet, "TKBRep", "TKernel", "TKMath", "TKGeomBase", "TKGeomAlgo", "TKG2d", "TKTopAlgo", "TKG3d", "TKBool", "TKShHealing", "TKBO")
OCCT_SHARED(TKOffset, "TKFillet", "TKBRep", "TKTopAlgo", "TKMath", "TKernel", "TKGeomBase", "TKG2d", "TKG3d", "TKGeomAlgo", "TKShHealing", "TKBO", "TKPrim", "TKBool")
OCCT_SHARED(TKFeat, "TKBRep", "TKTopAlgo", "TKGeomAlgo", "TKMath", "TKernel", "TKGeomBase", "TKPrim", "TKG2d", "TKBO", "TKG3d", "TKBool", "TKShHealing")
OCCT_SHARED(TKMesh, "TKernel", "TKMath", "TKBRep", "TKTopAlgo", "TKShHealing", "TKGeomBase", "TKG3d", "TKG2d")
OCCT_SHARED(TKXMesh, "TKBRep", "TKMath", "TKernel", "TKG2d", "TKG3d", "TKMesh")
OCCT_SHARED(TKShHealing, "TKBRep", "TKernel", "TKMath", "TKG2d", "TKTopAlgo", "TKG3d", "TKGeomBase", "TKGeomAlgo")
OCCT_SHARED(TKExpress, "TKernel")

// Visualization (headless)
OCCT_SHARED(TKService, "TKernel", "TKMath")
OCCT_SHARED(TKV3d, "TKBRep", "TKMath", "TKernel", "TKService", "TKShHealing", "TKTopAlgo", "TKG2d", "TKG3d", "TKGeomBase", "TKMesh", "TKGeomAlgo", "TKHLR")
OCCT_SHARED(TKMeshVS, "TKV3d", "TKMath", "TKService", "TKernel", "TKG3d", "TKG2d")

// ApplicationFramework
OCCT_SHARED(TKCDF, "TKernel")
OCCT_SHARED(TKLCAF, "TKCDF", "TKernel")
OCCT_SHARED(TKCAF, "TKernel", "TKGeomBase", "TKBRep", "TKTopAlgo", "TKMath", "TKG2d", "TKG3d", "TKCDF", "TKLCAF", "TKBO")
OCCT_SHARED(TKBinL, "TKCDF", "TKernel", "TKLCAF")
OCCT_SHARED(TKXmlL, "TKCDF", "TKernel", "TKMath", "TKLCAF")
OCCT_SHARED(TKBin, "TKBRep", "TKMath", "TKernel", "TKG2d", "TKG3d", "TKCAF", "TKCDF", "TKLCAF", "TKBinL")
OCCT_SHARED(TKXml, "TKCDF", "TKernel", "TKMath", "TKBRep", "TKG2d", "TKGeomBase", "TKG3d", "TKLCAF", "TKCAF", "TKXmlL")
OCCT_SHARED(TKStdL, "TKernel", "TKCDF", "TKLCAF")
OCCT_SHARED(TKStd, "TKernel", "TKCDF", "TKCAF", "TKLCAF", "TKBRep", "TKMath", "TKG2d", "TKG3d", "TKStdL")
OCCT_SHARED(TKTObj, "TKCDF", "TKernel", "TKMath", "TKLCAF")
OCCT_SHARED(TKBinTObj, "TKCDF", "TKernel", "TKTObj", "TKMath", "TKLCAF", "TKBinL")
OCCT_SHARED(TKXmlTObj, "TKCDF", "TKernel", "TKTObj", "TKMath", "TKLCAF", "TKXmlL")
OCCT_SHARED(TKVCAF, "TKernel", "TKGeomBase", "TKBRep", "TKTopAlgo", "TKMath", "TKService", "TKG2d", "TKG3d", "TKCDF", "TKLCAF", "TKBO", "TKCAF", "TKV3d")

// DataExchange
OCCT_SHARED(TKDE, "TKernel", "TKMath", "TKBRep")
OCCT_SHARED(TKXSBase, "TKBRep", "TKernel", "TKMath", "TKG2d", "TKG3d", "TKTopAlgo", "TKGeomBase", "TKShHealing")
OCCT_SHARED(TKDESTEP, "TKDE", "TKBRep", "TKernel", "TKMath", "TKXSBase", "TKTopAlgo", "TKG2d", "TKCAF", "TKCDF", "TKLCAF", "TKG3d", "TKXCAF", "TKShHealing", "TKGeomBase", "TKGeomAlgo")
OCCT_SHARED(TKDEIGES, "TKBRep", "TKDE", "TKernel", "TKMath", "TKTopAlgo", "TKShHealing", "TKXSBase", "TKGeomBase", "TKGeomAlgo", "TKBool", "TKPrim", "TKCDF", "TKLCAF", "TKG2d", "TKG3d", "TKXCAF")
OCCT_SHARED(TKDESTL, "TKDE", "TKernel", "TKMath", "TKBRep", "TKG2d", "TKG3d", "TKTopAlgo", "TKLCAF", "TKXCAF")
OCCT_SHARED(TKDEVRML, "TKBRep", "TKDE", "TKTopAlgo", "TKMath", "TKGeomBase", "TKernel", "TKPrim", "TKG2d", "TKG3d", "TKMesh", "TKHLR", "TKRWMesh", "TKService", "TKGeomAlgo", "TKV3d", "TKLCAF", "TKXCAF", "TKXSBase")
OCCT_SHARED(TKDECascade, "TKBin", "TKBinL", "TKBinTObj", "TKBinXCAF", "TKBRep", "TKStd", "TKXml", "TKXmlL", "TKXmlTObj", "TKXmlXCAF", "TKDE", "TKernel", "TKMath", "TKLCAF", "TKXCAF", "TKStdL", "TKCDF")
OCCT_SHARED(TKDEOBJ, "TKernel", "TKMath", "TKMesh", "TKXCAF", "TKLCAF", "TKV3d", "TKBRep", "TKG3d", "TKDE", "TKService", "TKRWMesh")
OCCT_SHARED(TKDEPLY, "TKernel", "TKMath", "TKMesh", "TKXCAF", "TKLCAF", "TKV3d", "TKBRep", "TKG3d", "TKDE", "TKService", "TKRWMesh")
OCCT_SHARED(TKXCAF, "TKBRep", "TKernel", "TKMath", "TKService", "TKG2d", "TKTopAlgo", "TKV3d", "TKCDF", "TKLCAF", "TKG3d", "TKCAF", "TKVCAF")
OCCT_SHARED(TKXmlXCAF, "TKXmlL", "TKBRep", "TKCDF", "TKMath", "TKernel", "TKService", "TKG2d", "TKGeomBase", "TKCAF", "TKG3d", "TKLCAF", "TKXCAF", "TKXml")
OCCT_SHARED(TKBinXCAF, "TKBRep", "TKXCAF", "TKMath", "TKService", "TKernel", "TKBinL", "TKG2d", "TKCAF", "TKCDF", "TKG3d", "TKLCAF", "TKBin")
OCCT_SHARED(TKRWMesh, "TKernel", "TKMath", "TKMesh", "TKXCAF", "TKLCAF", "TKV3d", "TKBRep", "TKG3d", "TKDE", "TKService")

#undef OCCT_SHARED

group("opencascade", x) {
    x.add_deps({
        ":TKernel", ":TKMath", ":TKG2d", ":TKG3d", ":TKGeomBase", ":TKBRep",
        ":TKGeomAlgo", ":TKTopAlgo", ":TKPrim", ":TKBO", ":TKBool", ":TKHLR",
        ":TKHelix", ":TKFillet", ":TKOffset", ":TKFeat", ":TKMesh", ":TKXMesh",
        ":TKShHealing", ":TKExpress", ":TKService", ":TKV3d", ":TKMeshVS",
        ":TKCDF", ":TKLCAF", ":TKCAF", ":TKBinL", ":TKXmlL", ":TKBin",
        ":TKXml", ":TKStdL", ":TKStd", ":TKTObj", ":TKBinTObj", ":TKXmlTObj",
        ":TKVCAF", ":TKDE", ":TKXSBase", ":TKDESTEP", ":TKDEIGES", ":TKDESTL",
        ":TKDEVRML", ":TKDECascade", ":TKDEOBJ", ":TKDEPLY", ":TKXCAF",
        ":TKXmlXCAF", ":TKBinXCAF", ":TKRWMesh",
    });
}
