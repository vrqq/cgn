#include <cgn>

git("sqlcipher.git", x) {
    x.repo = "https://github.com/sqlcipher/sqlcipher.git";
    x.commit_id = "355d4db92d3404e71faa8088d071a71d767807f4";
}

// SQLCipher's canonical repository stores generated sqlite3.c/sqlite3.h out
// of tree. Generate the amalgamation once, then compile it with CGN's native
// C/C++ rules so toolchain, runtime, sanitizer, and architecture settings are
// inherited from the selected CGN configuration.
shell_script("_amalgamation", x, "@cgn.d//library/cxx/cxx.cgn.cc") {
    if (x.cfg["os"] != "win" && x.cfg["os"] != "linux" && x.cfg["os"] != "mac") {
        x.opt->set_fail("SQLCipher supports Windows, Linux, and macOS only.");
        return;
    }

    cxx::CxxToolchainInfo toolchain =
        cxx::CxxInterpreter::test_param(x.cfg, "minimum");
    cgn::CGNTargetMaker *mk = x.opt->confirm();
    if (!mk)
        return;

    const cgn::CGNPath gen_dir = cgn::make_path_base_out("amalgamation");
    const std::string source_dir =
        api.rebase_path("repo", "", x.opt->src_prefix);
    const std::string output_dir = api.rebase_path(gen_dir, "", mk);
    api.mkdir(output_dir);

    x.worker.append_pushd(gen_dir, mk);
    if (x.cfg["host_os"] == "win") {
        const std::string makefile = source_dir + "/Makefile.msc";
        std::string command;
        if (!toolchain.env_loader_script.empty())
            command = toolchain.env_loader_script + " && ";
        command += "nmake /nologo /f "
                + api.shell_escape(makefile, x.cfg["host_shell"])
                + " " + api.shell_escape("TOP=" + source_dir, x.cfg["host_shell"])
                + " sqlite3.c sqlite3.h sqlite3ext.h shell.c";
        x.worker.append_escaped_cmd(command);
    }
    else {
        x.worker.append_setenv("CC", api.shell_escape(toolchain.exe_cc, x.cfg["host_shell"]));
        x.worker.append_cmd({source_dir + "/configure"});
        x.worker.append_cmd({"make", "sqlite3.c", "sqlite3.h", "sqlite3ext.h", "shell.c"});
    }
    x.worker.append_popd();

    x.extra_watch_files = {
        cgn::make_path_base_script("repo/VERSION"),
        cgn::make_path_base_script(
            x.cfg["host_os"] == "win" ? "repo/Makefile.msc" : "repo/configure"),
    };
    x.script_outputs = {
        cgn::make_path_base_out("amalgamation/sqlite3.c"),
        cgn::make_path_base_out("amalgamation/sqlite3.h"),
        cgn::make_path_base_out("amalgamation/sqlite3ext.h"),
        cgn::make_path_base_out("amalgamation/shell.c"),
    };
    x.analysis_outputs = {gen_dir};
}

static void configure_sqlcipher(cxx::CxxContext &x) {
    x.defines = {
        "SQLITE_HAS_CODEC=1",
        "SQLITE_TEMP_STORE=2",
        "SQLITE_THREADSAFE=1",
        "SQLITE_EXTRA_INIT=sqlcipher_extra_init",
        "SQLITE_EXTRA_SHUTDOWN=sqlcipher_extra_shutdown",
        "SQLITE_ENABLE_COLUMN_METADATA=1",
        "SQLITE_ENABLE_FTS3=1",
        "SQLITE_ENABLE_FTS4=1",
        "SQLITE_ENABLE_FTS5=1",
        "SQLITE_ENABLE_JSON1=1",
        "SQLITE_ENABLE_RTREE=1",
        "SQLITE_DEFAULT_SYNCHRONOUS=1",
        "SQLITE_DEFAULT_WAL_SYNCHRONOUS=1",
        "SQLCIPHER_CRYPTO_OPENSSL=1",
    };

    // Keep the crypto provider identical on every supported platform and use
    // the repository's pinned OpenSSL build, including arm64 macOS.
    x.add_dep("@third_party//openssl", cxx::inherit);
    if (x.cfg["os"] == "linux")
        x.pub.ldflags += {"-ldl", "-lpthread"};
    else if (x.cfg["os"] == "win")
        x.pub.ldflags += {"Crypt32.lib", "Ws2_32.lib"};
}

cxx_static("sqlcipher", x) {
    cgn::CGNTarget generated = x.add_dep(":_amalgamation", cxx::order_dep);
    const std::string gen_dir = generated.outputs[0];
    x.srcs = {"compat/sqlcipher_amalgamation.c"};
    x.include_dirs = x.pub.include_dirs = {
        cgn::make_path_base_working(gen_dir),
    };
    configure_sqlcipher(x);
}

cxx_executable("sqlcipher_shell", x) {
    cgn::CGNTarget generated = x.add_dep(":_amalgamation", cxx::order_dep);
    const std::string gen_dir = generated.outputs[0];
    x.srcs = {cgn::make_path_base_working(gen_dir + "/shell.c")};
    x.include_dirs = {cgn::make_path_base_working(gen_dir)};
    x.perferred_binary_name =
        x.cfg["os"] == "win" ? "sqlcipher.exe" : "sqlcipher";
    if (x.cfg["os"] == "linux" || x.cfg["os"] == "mac") {
        x.defines = {"_GNU_SOURCE=1"};
        x.ldflags = {"-lm"};
    }
    x.add_dep(":sqlcipher", cxx::private_dep);
}

alias("sqlcipher_static", x) {
    x.actual_label = ":sqlcipher";
}
