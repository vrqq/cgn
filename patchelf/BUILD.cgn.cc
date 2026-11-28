#include <cgn>

// patchelf 0.19.3
git("patchelf.git", x) {
    x.repo = "https://github.com/NixOS/patchelf.git";
    x.commit_id = "2b4b49d36b62690860414dd127f567be4f1f3208";
    x.dest_dir = "repo";
}

cxx_sources("patchelf_sources", x) {
    x.add_dep(":patchelf.git", cxx::order_dep);
    x.include_dirs = {"repo/src"};
    x.srcs = {"repo/src/patchelf.cc"};
    x.defines = {"PACKAGE_STRING=\"patchelf 0.19.3\""};
}

cxx_executable("exe", x) {
    x.add_dep(":patchelf_sources", cxx::private_dep);
}

alias("patchelf", x) {
    x.actual_label = ":exe";
}
