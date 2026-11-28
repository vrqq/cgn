#include <cgn>

git("jsoncpp.git", x) {
    x.repo = "https://github.com/open-source-parsers/jsoncpp.git";
    x.commit_id = "8519b8381f3c741ad1421f88237b1deda0b11412";
    x.dest_dir = "repo";
}

cxx_static("jsoncpp", x) {
    x.include_dirs = x.pub.include_dirs = {"repo/include"};
    x.defines = {"JSON_USE_EXCEPTION=0"}; // "JSON_HAS_INT64"
    x.srcs = {
        "repo/src/lib_json/json_reader.cpp",
        "repo/src/lib_json/json_value.cpp",
        "repo/src/lib_json/json_writer.cpp",
    };

}
