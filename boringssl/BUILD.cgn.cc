#include <cgn>
#include "sources.cgn.h"

// BoringSSL refs/tags/0.20261105.0
git("boringssl.git", x) {
    x.repo = "https://boringssl.googlesource.com/boringssl";
    x.commit_id = "5e7f7792f2223216967aa9abc6be8e5b1727e41d";
    x.dest_dir = "repo";
}

namespace {

template<typename RV = std::string>
std::vector<RV> src_prefix(const std::vector<std::string> &srcs) {
    std::vector<RV> result;
    result.reserve(srcs.size());
    for (const auto &src : srcs)
        result.push_back(RV{"repo/" + src});
    return result;
}

bool is_msan(cxx::CxxContext &x) {
    return x.cfg["cxx_msan"] != "";
}

void apply_build_settings(cxx::CxxContext &x, bool shared = false,
                          bool implementation = true) {
    x.add_dep(":boringssl.git", cxx::order_dep);
    x.include_dirs += src_prefix<cgn::CGNPath>({"include"});
    x.pub.include_dirs += src_prefix<cgn::CGNPath>({"include"});

    if (implementation)
        x.defines += {"BORINGSSL_IMPLEMENTATION"};
    if (shared) {
        x.defines += {"BORINGSSL_SHARED_LIBRARY"};
        x.pub.defines += {"BORINGSSL_SHARED_LIBRARY"};
    }

    if (x.cfg["cxx_toolchain"] == "msvc") {
        x.cflags += {
            "/wd4100", "/wd4127", "/wd4244", "/wd4267", "/wd4702",
            "/wd4706",
        };
    }

    // MSAN cannot instrument the assembly implementation. The native MSVC
    // assembler also cannot consume BoringSSL's NASM sources, so use the
    // portable implementation there as well.
    if (is_msan(x) || x.cfg["cxx_toolchain"] == "msvc") {
        x.defines += {"OPENSSL_NO_ASM"};
        x.pub.defines += {"OPENSSL_NO_ASM"};
    }

    if (x.cfg["os"] == "win") {
        x.defines += {
            "_HAS_EXCEPTIONS=0", "NOMINMAX", "WIN32_LEAN_AND_MEAN",
            "_CRT_SECURE_NO_WARNINGS",
        };
    }
    else if (x.cfg["os"] == "linux") {
        x.defines += {"_XOPEN_SOURCE=700"};
        if (x.cfg["cxx_toolchain"] == "gcc")
            x.cflags += {"-Wno-free-nonheap-object"};
        else if (x.cfg["cxx_toolchain"] == "llvm")
            x.cflags += {"-Wctad-maybe-unsupported", "-Wframe-larger-than=25344"};
    }
}

void add_crypto_sources(cxx::CxxContext &x, bool shared) {
    x.srcs = src_prefix(bcm_sources + crypto_sources);
    apply_build_settings(x, shared);
    if (!is_msan(x) && x.cfg["cxx_toolchain"] != "msvc")
        x.srcs += src_prefix(bcm_sources_asm + crypto_sources_asm);
}

} // namespace

// Compile once per linkage model. Shared builds require
// BORINGSSL_SHARED_LIBRARY while static builds must not define it.
cxx_sources("crypto_sources", x) { add_crypto_sources(x, false); }
cxx_sources("crypto_shared_sources", x) { add_crypto_sources(x, true); }

cxx_sources("ssl_sources", x) {
    x.srcs = src_prefix(ssl_sources);
    apply_build_settings(x);
}
cxx_sources("ssl_shared_sources", x) {
    x.srcs = src_prefix(ssl_sources);
    apply_build_settings(x, true);
}

cxx_sources("pki_sources", x) {
    x.srcs = src_prefix(pki_sources);
    apply_build_settings(x);
}
cxx_sources("pki_shared_sources", x) {
    x.srcs = src_prefix(pki_sources);
    apply_build_settings(x, true);
}

// Conventional split libraries.
cxx_static("crypto", x) {
    x.perferred_binary_name = x.cfg["os"] == "win" ? "crypto.lib" : "libcrypto.a";
    x.add_dep(":crypto_sources", cxx::inherit | cxx::archive);
}
cxx_static("ssl", x) {
    x.perferred_binary_name = x.cfg["os"] == "win" ? "ssl.lib" : "libssl.a";
    x.add_dep(":ssl_sources", cxx::inherit | cxx::archive);
    x.add_dep(":crypto", cxx::inherit);
}
cxx_static("pki", x) {
    x.perferred_binary_name = x.cfg["os"] == "win" ? "pki.lib" : "libpki.a";
    x.add_dep(":pki_sources", cxx::inherit | cxx::archive);
    x.add_dep(":crypto", cxx::inherit);
}

cxx_shared("crypto_shared", x) {
    x.perferred_binary_name = x.cfg["os"] == "win" ? "crypto.dll" : "libcrypto.so";
    x.add_dep(":crypto_shared_sources", cxx::inherit);
}
cxx_shared("ssl_shared", x) {
    x.perferred_binary_name = x.cfg["os"] == "win" ? "ssl.dll" : "libssl.so";
    x.add_dep(":ssl_shared_sources", cxx::inherit);
    x.add_dep(":crypto_shared", cxx::inherit | cxx::_no_whole);
}
cxx_shared("pki_shared", x) {
    x.perferred_binary_name = x.cfg["os"] == "win" ? "pki.dll" : "libpki.so";
    x.add_dep(":pki_shared_sources", cxx::inherit);
    x.add_dep(":crypto_shared", cxx::inherit | cxx::_no_whole);
}

// A single archive/shared object for consumers which do not want the split
// OpenSSL-compatible libraries.
cxx_static("libboringssl", x) {
    x.perferred_binary_name = x.cfg["os"] == "win" ? "boringssl.lib" : "libboringssl.a";
    x.add_dep(":crypto_sources", cxx::inherit | cxx::archive);
    x.add_dep(":ssl_sources", cxx::inherit | cxx::archive);
    x.add_dep(":pki_sources", cxx::inherit | cxx::archive);
}
cxx_shared("libboringssl_shared", x) {
    x.perferred_binary_name = x.cfg["os"] == "win" ? "boringssl.dll" : "libboringssl.so";
    x.add_dep(":crypto_shared_sources", cxx::inherit);
    x.add_dep(":ssl_shared_sources", cxx::inherit);
    x.add_dep(":pki_shared_sources", cxx::inherit);
}

cxx_executable("bssl", x) {
    x.srcs = src_prefix(bssl_sources);
    apply_build_settings(x, false, false);
    x.add_dep(":ssl", cxx::private_dep);
    x.add_dep(":pki", cxx::private_dep);
}

// Test support and the two upstream aggregate test binaries.
cxx_sources("_test_support", x) {
    x.srcs = src_prefix(test_support_sources);
    if (x.cfg["cxx_toolchain"] != "msvc")
        x.srcs += src_prefix(test_support_sources_asm);
    apply_build_settings(x, false, false);
    x.add_dep("@third_party//googletest", cxx::inherit);
}
cxx_executable("ssl_test", x) {
    x.srcs = src_prefix(ssl_test_sources);
    apply_build_settings(x, false, false);
    x.add_dep(":ssl", cxx::private_dep);
    x.add_dep(":_test_support", cxx::private_dep);
}
cxx_executable("crypto_test", x) {
    x.srcs = src_prefix(crypto_test_sources);
    apply_build_settings(x, false, false);
    x.add_dep(":crypto", cxx::private_dep);
    x.add_dep(":_test_support", cxx::private_dep);
}
