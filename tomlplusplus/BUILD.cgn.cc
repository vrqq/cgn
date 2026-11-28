#include <cgn>

git("tomlplusplus.git", x) {
    x.repo = "https://github.com/marzer/tomlplusplus.git";
    x.commit_id = "efd80e03356af65c7d4e61c56ffb326b34f8d0f4";
    x.dest_dir = "repo";
}

cxx_sources("tomlplusplus", x) {
    x.pub.include_dirs = {"repo/include"};
    if (x.cfg["os"] == "linux")
        x.pub.cflags = {"-Wno-misleading-indentation"};
}
