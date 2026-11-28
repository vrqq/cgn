#include <cgn>

git("tinyxml2.git", x) {
    x.repo = "https://github.com/leethomason/tinyxml2.git";
    x.commit_id = "9148bdf719e997d1f474be6bcc7943881046dba1";
    x.dest_dir = "repo";
}

cxx_sources("tinyxml2", x) {
    x.pub.include_dirs = {"repo"};
    x.srcs = {"repo/tinyxml2.cpp"};
}
