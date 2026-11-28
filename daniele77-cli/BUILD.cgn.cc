#include <cgn>

// cli 2.3.0
git("daniele77-cli.git", x) {
    x.repo = "https://github.com/daniele77/cli.git";
    x.commit_id = "d3771d0ddb9f1dda045c0ade964c35d11efb0ad1";
    x.dest_dir  = "repo";
}

cxx_sources("daniele77-cli", x) {
    x.pub.include_dirs = {"repo/include"};
}
