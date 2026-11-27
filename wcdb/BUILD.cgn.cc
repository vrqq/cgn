#include <cgn>
#include <vector>

git("wcdb.git", x) {
    x.repo = "https://github.com/Tencent/wcdb.git";
    x.commit_id = "df808591b9f9a9ab42156006819c3550d5af13a3";
}

namespace {

const std::vector<std::string> wcdb_source_dirs = {
    "repo/src/common/base",
    "repo/src/common/core",
    "repo/src/common/core/assemble",
    "repo/src/common/core/cipher",
    "repo/src/common/core/compression",
    "repo/src/common/core/config",
    "repo/src/common/core/fts",
    "repo/src/common/core/fts/auxfunction",
    "repo/src/common/core/fts/tokenizer",
    "repo/src/common/core/function",
    "repo/src/common/core/function/scalar",
    "repo/src/common/core/integrity",
    "repo/src/common/core/migration",
    "repo/src/common/core/operate",
    "repo/src/common/core/sqlite",
    "repo/src/common/core/vacuum",
    "repo/src/common/platform",
    "repo/src/common/utility",
    "repo/src/common/winq",
    "repo/src/common/winq/extension",
    "repo/src/common/winq/identifier",
    "repo/src/common/winq/statement",
    "repo/src/common/winq/syntax",
    "repo/src/common/winq/syntax/const",
    "repo/src/common/winq/syntax/identifier",
    "repo/src/common/winq/syntax/stmt",
    "repo/src/cpp",
    "repo/src/cpp/Operation",
    "repo/src/cpp/builtin",
    "repo/src/cpp/chaincall",
    "repo/src/cpp/core",
    "repo/src/cpp/orm",
    "repo/src/cpp/orm/binding",
    "repo/src/cpp/orm/fts",
    "repo/src/cpp/orm/macro",
};

// Repair sources use a narrow codec bridge supplied by the external
// SQLCipher amalgamation wrapper; no downloaded WCDB or SQLCipher file is
// patched.
const std::vector<std::string> wcdb_repair_dirs = {
    "repo/src/common/repair",
    "repo/src/common/repair/basic",
    "repo/src/common/repair/crawl",
    "repo/src/common/repair/factory",
    "repo/src/common/repair/mechanic",
    "repo/src/common/repair/parse",
    "repo/src/common/repair/sqlite",
    "repo/src/common/repair/utility",
};

void configure_wcdb(cxx::CxxContext &x) {
    for (const std::string &dir : wcdb_source_dirs) {
        x.srcs += {dir + "/*.c", dir + "/*.cpp"};
        x.include_dirs += {dir};
        x.pub.include_dirs += {dir};
    }
    for (const std::string &dir : wcdb_repair_dirs) {
        x.srcs += {dir + "/*.c", dir + "/*.cpp"};
        x.include_dirs += {dir};
        x.pub.include_dirs += {dir};
    }

    x.srcs += {"compat/sqlite3_wcdb_compat.cpp"};
    x.include_dirs += {"compat", "repo/src"};
    x.pub.include_dirs += {"include", "repo/src"};
    x.defines = {
        "SQLITE_HAS_CODEC=1",
        "SQLITE_DEFAULT_SYNCHRONOUS=1",
        "SQLITE_DEFAULT_WAL_SYNCHRONOUS=1",
        "SQLITE_WCDB=0",
        "WCDB_ZSTD=1",
        "WCDB_USE_BUILTIN_SQLITE_REPAIR=0",
    };
    if (x.cfg["os"] == "linux")
        x.defines += {"_GNU_SOURCE=1"};

    // Standard SQLCipher names a few internal hooks differently from WCDB.
    // Force-include the external compatibility declarations; public-API
    // fallbacks live in this target and codec access lives in SQLCipher's
    // out-of-repo amalgamation wrapper.
    if (x.cfg["cxx_toolchain"] == "msvc") {
        x.cflags += {
            "/FI@third_party/wcdb/compat/sqlite3_wcdb_compat.h",
            "/utf-8",
            "/wd4068",
            "/wd4251",
            "/wd4715",
            "/wd4996",
        };
    }
    else {
        x.cflags += {
            "-include@third_party/wcdb/compat/sqlite3_wcdb_compat.h",
            "-Wno-unknown-pragmas",
            "-Wno-deprecated-declarations",
        };
    }

    x.add_dep("@third_party//sqlcipher", cxx::inherit);
    x.add_dep("@third_party//zstd:zstd_static", cxx::inherit);
    x.add_dep("@third_party//zlib:z_static", cxx::inherit);

    if (x.cfg["os"] == "linux")
        x.pub.ldflags += {"-lpthread", "-ldl"};
}

} // namespace

cxx_static("wcdb", x) {
    configure_wcdb(x);
}

cxx_executable("wcdb_smoke", x) {
    x.srcs = {"compat/wcdb_smoke.cpp"};
    x.add_dep(":wcdb", cxx::private_dep);
}

alias("WCDB", x) {
    x.actual_label = ":wcdb";
}

alias("wcdb_static", x) {
    x.actual_label = ":wcdb";
}
