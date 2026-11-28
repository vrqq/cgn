// http://luajit.org
#include <cgn>
#include <algorithm>

static const std::string repo = "repo";

// Jan 1, 2024
git("luajit.git", x) {
    // x.repo = "https://luajit.org/git/luajit.git";
    x.repo = "https://github.com/LuaJIT/LuaJIT.git"; //mirrow
    x.commit_id = "a4f56a459a588ae768801074b46ba0adcfb49eb1";
    x.dest_dir = repo;
}

shell_script("build_luajit", x, "@cgn.d//library/cxx/cxx.cgn.cc") {
    x.cfg.visit_keys({"os", "cpu", "host_os", "host_cpu"});
    x.add_dep(":luajit.git", x.cfg);

    cgn::Configuration host_rel = api.query_config("host_release").first;
    auto cinfo = cxx::CxxInterpreter::test_param(x.cfg, "default");
    auto cinfo_host = cxx::CxxInterpreter::test_param(host_rel);

    auto remove_flag = [](std::vector<std::string> &flags,
                          const std::string &flag) {
        flags.erase(std::remove(flags.begin(), flags.end(), flag), flags.end());
    };
    for (const auto &flag : std::vector<std::string>{
             "-fcoverage-mapping", "-fprofile-instr-generate"}) {
        remove_flag(cinfo.c_arg.cflags, flag);
        remove_flag(cinfo.cpp_arg.cflags, flag);
    }
    cinfo.c_arg.cflags += {"-D_GNU_SOURCE"};
    if (x.cfg["os"] == "mac") {
        x.worker.append_setenv("MACOSX_DEPLOYMENT_TARGET",
            x.cfg["cpu"] == "arm64"
                ? "${MACOSX_DEPLOYMENT_TARGET:-11.0}"
                : "${MACOSX_DEPLOYMENT_TARGET:-10.13}");
    }

    x.script_outputs = {
        cgn::make_path_base_out("install/bin/luajit"),
        cgn::make_path_base_out("install/lib/libluajit-5.1.a"),
        cgn::make_path_base_out(x.cfg["os"] == "mac"
            ? "install/lib/libluajit-5.1.dylib" : "install/lib/libluajit-5.1.so"),
    };

    x.analysis_outputs = {cgn::make_path_base_out("install")};

    cgn::CGNTargetMaker *mk = x.opt->confirm();
    if (!mk)
        return ;

    std::string insdir = api.rebase_path(cgn::make_path_base_out("install"), "", mk);
    std::string srcdir = api.rebase_path("repo", "", mk);
    if (x.cfg["host_os"] != "win") {
        std::string t_cflags = api.convert_list_to_string(cinfo.c_arg.cflags);
        std::string t_ldflags_x = api.convert_list_to_string(cinfo.exe_arg.ldflags);
        std::string t_ldflags_s = api.convert_list_to_string(cinfo.so_arg.ldflags);
        std::string h_cflags = api.convert_list_to_string(cinfo_host.c_arg.cflags);
        std::string h_ldflags = api.convert_list_to_string(cinfo_host.exe_arg.ldflags);
        x.worker.append_cmd({"make", "-C", srcdir, "clean"});
        x.worker.append_cmd({"make", "-j4",
            "-C", srcdir, 
            "PREFIX=" + insdir, 
            "HOST_CC=" + cinfo_host.exe_cc,
            "HOST_LDFLAGS=" + h_ldflags,
            h_cflags.empty()? "": ("HOST_CFLAGS=" + h_cflags),
            "CC=" + cinfo.exe_cc,
            "TARGET_LDFLAGS=" + t_ldflags_x,
            "TARGET_SHLDFLAGS=" + t_ldflags_s,
            t_cflags.empty()? "" : ("TARGET_CFLAGS=" + t_cflags),
            "install"});
        x.worker.append_cmd({"make", "-C", srcdir, "clean"});
    }
    else {
        x.worker.append_cmd({
            "cmd.exe", "/c", api.rebase_path("repo/src/msvcbuild.bat", "", mk)
        });
    }
}

cxx_prebuilt("luajit", x)
{
    cgn::CGNTarget inst_target = x.add_dep(":build_luajit");
    std::string dir = inst_target.outputs[0];
    x.pub.include_dirs = {cgn::make_path_base_working(dir + "/include/luajit-2.1")};
    if (x.cfg["os"] == "win") //untested
        x.files = {cgn::make_path_base_working(dir + "/lib/luajit.lib")};
    else
        x.files = {cgn::make_path_base_working(dir + "/lib/libluajit-5.1.a")};
}
