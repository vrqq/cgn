#include <cgn>

git("nlohmann_json.git", x) {
    x.repo = "https://github.com/nlohmann/json.git";
    x.commit_id = "55f93686c01528224f448c19128836e7df245f72";
    x.dest_dir = "repo";
}

cxx_sources("nlohmann_json", x) {
    x.pub.include_dirs = {"repo/single_include"};
}
