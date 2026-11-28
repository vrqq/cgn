#include <cgn>

// fmt 12.2.1
git("fmt.git", x) {
    x.repo = "https://github.com/fmtlib/fmt.git";
    x.dest_dir = "repo";
    x.commit_id = "208219daff58f2a7438f6931cc2ddc358acf33ef";
}

// cxx_prebuilt("header", x) {
//     x.pub.include_dirs = {"repo/include"};
// }
cxx_static("fmt", x) {
    x.include_dirs = x.pub.include_dirs = {"repo/include"};
    x.srcs = {"repo/src/format.cc", "repo/src/os.cc"};
}
