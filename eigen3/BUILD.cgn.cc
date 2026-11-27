#include <cgn>

// Eigen3 5.0.1 (aka 3.5.0.1)
git("eigen3.git", x) {
    x.repo = "https://gitlab.com/libeigen/eigen.git";
    x.commit_id = "bc3b39870ecb690a623a3f49149a358b95c5781d";
    x.dest_dir = "repo";
}

// Eigen is a header-only C++ library.
cxx_sources("eigen3", x) {
    x.pub.include_dirs = {"repo"};
}
