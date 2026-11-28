#include <cgn>

static const std::string EXPAT_ROOT = "repo/expat";

// Expat 2.11.0
git("libexpat.git", x) {
    x.repo = "https://github.com/libexpat/libexpat.git";
    x.dest_dir = "repo";
    x.commit_id = "bbdb35e85b68284cb20ad8876c56e9b80175babb";
}

cxx_static("expat_static", x) {
    x.pub.include_dirs = {EXPAT_ROOT + "/lib"};
    x.include_dirs = {EXPAT_ROOT + "/lib"};

    x.srcs = {
        EXPAT_ROOT + "/lib/xcs.c",
        EXPAT_ROOT + "/lib/xmlparse.c",
        EXPAT_ROOT + "/lib/xmlrole.c",
        EXPAT_ROOT + "/lib/xmltok.c",
        EXPAT_ROOT + "/lib/xmltok_impl.c",
        EXPAT_ROOT + "/lib/xmltok_ns.c"
    };
    if (x.cfg["os"] == "mac")
        x.srcs += {EXPAT_ROOT + "/lib/random_arc4random_buf.c"};

    x.defines = {"XML_STATIC"};
}

alias("libexpat", x) {
    x.actual_label = ":expat_static";
}
