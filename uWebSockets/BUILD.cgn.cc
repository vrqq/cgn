#include <cgn>

git("uWebSockets.git", x) {
    x.repo = "https://github.com/uNetworking/uWebSockets.git";
    x.commit_id = "045bbc11ef4f3ec933c112579d3e8922302a798b"; // v20.81.0
    x.dest_dir = "repo";
}

// file_utility("copy_include", x) {
//     x.copy_on_build({"*"}, cgn::make_path_base_script("repo/src"), cgn::make_path_base_script("repo_include/uWebSockets"));
// }

cxx_prebuilt("uWebSockets", x) {
    x.pub.include_dirs = {"repo/src"};
    x.pub.defines = {
        "WITH_LIBUV=1",
        "WITH_OPENSSL=1",
        "WITH_ASIO=1",
    };

    if (x.cfg["os"] == "win")
        x.pub.cflags += {
            "/wd4996"
        };
    
    x.add_dep("@third_party//uSockets");
    x.add_dep("@third_party//openssl");
    x.add_dep("@third_party//zlib");
} //cxx_prebuilt("uWebSockets")
