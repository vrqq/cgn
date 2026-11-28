#include <cgn>

// pybind11 3.1.0
git("pybind11.git", x) {
    x.repo = "https://github.com/pybind/pybind11.git";
    x.commit_id = "97bf890db679505a14dfe547a5e77bb2bd05dc90";
    x.dest_dir = "repo";
}

cxx_prebuilt("pybind11", x) {
    x.pub.include_dirs = {"repo/include", "/usr/include/python3.12"};
}
