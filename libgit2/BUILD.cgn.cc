#include "cgn"

git("libgit2.git", x) {
    x.repo = "https://github.com/libgit2/libgit2.git";
    x.commit_id = "49e408b3208bc3093757a1c2db938d3590f3f412"; // v1.9.7
    x.dest_dir = "repo";
}

cmake("libgit2", x) {
    x.sources_dir = "repo";
    x.outputs = {"bin/git2", "lib64/libgit2.so", "lib64/libgit2.so.1.9", 
                 "lib64/libgit2.so.1.9.7"};
}
