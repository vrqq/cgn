#include <cgn>

// csv-parser 5.8.0
git("csv-parser.git", x) {
    x.repo = "https://github.com/vincentlaucsb/csv-parser.git";
    x.commit_id = "488581faf09a6314b7979c6f4a108bacdf85a861";
    x.dest_dir = "repo";
}

#define CSV_SOURCE_DIR "repo/include/internal/"
cxx_sources("csv-parser", x) {
    x.srcs = {
        CSV_SOURCE_DIR "col_names.cpp",
        CSV_SOURCE_DIR "csv_format.cpp",
        CSV_SOURCE_DIR "parser/driver.cpp",
        CSV_SOURCE_DIR "parser/guessing.cpp",
        CSV_SOURCE_DIR "parser/mmap.cpp",
        CSV_SOURCE_DIR "csv_reader.cpp",
        CSV_SOURCE_DIR "csv_reader_iterator.cpp",
        CSV_SOURCE_DIR "csv_row.cpp",
        CSV_SOURCE_DIR "csv_utility.cpp",
    };
    x.pub.include_dirs = {"repo/include"};
}
