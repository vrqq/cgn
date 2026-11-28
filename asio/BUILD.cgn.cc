#include <cgn>

// Asio 1.39.0
git("asio.git", x) {
    x.dest_dir = "repo";
    x.repo = "https://github.com/chriskohlhoff/asio.git";
    x.commit_id = "190a8d8daf1cc62909b4e0c72ff491ba264ca98e";
}

cxx_sources("without_ssl", x) {
    const static std::string base = "repo/asio";

    x.include_dirs = x.pub.include_dirs = {base + "/include"};
    x.defines = x.pub.defines = {
        "ASIO_STANDALONE", "ASIO_SEPARATE_COMPILATION"};

    x.srcs = {base + "/src/asio.cpp"};
}

cxx_sources("asio", x) {
    const static std::string base = "repo/asio";

    x.srcs = {base + "/src/asio_ssl.cpp"};
    x.add_dep(":without_ssl", cxx::inherit);
    x.add_dep("@third_party//openssl", cxx::inherit);
}
