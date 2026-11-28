#include <cgn>

git("cnl.git", x) {
    x.repo = "https://github.com/vrqq/cnl-fixing.git";
    x.commit_id = "3ef9b0e224f135dbfed9d210fa8bdf53367b18ff";
    x.dest_dir = "repo";
}

// Header only cpp library
cxx_prebuilt("cnl", x) {
    x.pub.include_dirs = {"repo/include"};
    x.pub.cflags = {"-Wno-deprecated-literal-operator"};
}
