#include "cgn"

git("libgit2.git", x) {
    x.repo = "https://github.com/libgit2/libgit2.git";
    x.commit_id = "49e408b3208bc3093757a1c2db938d3590f3f412"; // v1.9.7
    x.dest_dir = "repo";
}

cmake("libgit2", x) {
    x.sources_dir = "repo";
    x.vars["BUILD_TESTS"] = "OFF";
    if (x.cfg["os"] == "mac") {
        x.vars["CMAKE_INSTALL_LIBDIR"] = "lib";
        x.vars["CMAKE_PROJECT_libgit2_INCLUDE"] = api.rebase_path(
            api.get_filepath("@third_party//libgit2/macos.cmake"), "");
        x.outputs = {"bin/git2", "lib/libgit2.dylib", "lib/libgit2.1.9.dylib",
                     "lib/libgit2.1.9.7.dylib"};
    }
    else
        x.outputs = {"bin/git2", "lib64/libgit2.so", "lib64/libgit2.so.1.9",
                     "lib64/libgit2.so.1.9.7"};
}
