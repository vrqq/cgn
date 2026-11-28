#include <cgn>

git("SQLiteCpp.git", x) {
    x.repo = "https://github.com/SRombauts/SQLiteCpp.git";
    x.commit_id = "df0a28ca9733f687ab7ce77f070c0df84368a45e";
}

cxx_static("SQLiteCpp", x) {
    x.srcs = {
        "repo/src/Backup.cpp",
        "repo/src/Column.cpp",
        "repo/src/Database.cpp",
        "repo/src/Exception.cpp",
        "repo/src/Savepoint.cpp",
        "repo/src/Statement.cpp",
        "repo/src/Transaction.cpp"
    };
    x.defines = {
        // "SQLITE_ENABLE_COLUMN_METADATA", 
        // "SQLITE_HAS_CODEC"
    };
    x.include_dirs = x.pub.include_dirs = {"repo/include", "extra_error_category"};
    x.add_dep("@third_party//sqlite3", cxx::private_dep);
}
