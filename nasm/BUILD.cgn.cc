#include <cgn>
#include "src_list.cgn.h"
#include "@cgn.d/library/utility/shell_script.cgn.h"

// NASM 3.02
// git("nasm.git", x) {
//     x.repo = "https://github.com/netwide-assembler/nasm.git";
//     x.commit_id = "cd37b81b320ead83ca5a6bbce5da0a6456663bc6"; //NASM 2.16.03
//     x.dest_dir = "repo";
// }

// chromium deps version
git("nasm.git", x) {
    x.repo = "https://chromium.googlesource.com/chromium/deps/nasm";
    x.commit_id = "4a56d66ed9626d5a3ded5414c9d8b7f1a48ce065";
    x.dest_dir = "repo";
}

// nmake("nasm", x) {
//     x.makefile = "Mkfiles/msvc.mak";
//     x.cwd = "repo";
//     x.outputs = {"bin/nasm.exe"};
//     x.install_prefix_varname = "prefix";
//     x.install_target_name = "all";
// }

std::vector<std::string> add_prefix(const std::string &prefix, std::initializer_list<std::string> in) {
    std::vector<std::string> rv;
    for (auto it : in)
        rv.push_back(prefix + it);
    return rv;
}

static std::vector<std::string> add_prefix(const std::string &prefix,
                                           std::vector<std::string> in) {
    for (auto &item : in)
        item = prefix + item;
    return in;
}

shell_script("_prepare_sources", x) {
    x.add_dep(":nasm.git", x.cfg);
    cgn::CGNTargetMaker *mk = x.opt->confirm();
    if (!mk)
        return;

    const std::string source_dir = api.rebase_path("repo", "", mk);
    const std::string generated_dir =
        api.rebase_path(cgn::make_path_base_out("generated"), "", mk);

    x.worker.append_cmd({
        "sh", "-c", "cd " + api.shell_escape(source_dir, x.cfg["host_shell"]) +
        " && ./autogen.sh"
    });
    x.worker.append_cmd({"mkdir", "-p", generated_dir});
    x.worker.append_cmd({
        "sh", "-c", "cd " + api.shell_escape(generated_dir, x.cfg["host_shell"]) +
        " && " + api.shell_escape(source_dir + "/configure", x.cfg["host_shell"])
    });
    x.worker.append_cmd({"make", "-C", generated_dir, "-j4", "perlreq"});

    for (const auto &source : nasm_generated_sources)
        x.script_outputs += {cgn::make_path_base_out("generated/" + source)};
    x.script_outputs += {
        cgn::make_path_base_out("generated/config/config.h"),
        cgn::make_path_base_out("generated/version.h")
    };
    x.analysis_outputs = {cgn::make_path_base_out("generated")};
}

cxx_executable("nasm", x) {
    cgn::CGNTarget generated = x.add_dep(":_prepare_sources", cxx::order_dep);
    const std::string generated_dir = generated.outputs[0] + "/";
    x.include_dirs = {
        cgn::make_path_base_working(generated_dir),
        cgn::make_path_base_working(generated_dir + "include"),
        cgn::make_path_base_working(generated_dir + "x86"),
        cgn::make_path_base_working(generated_dir + "asm"),
        cgn::make_path_base_working(generated_dir + "disasm"),
        cgn::make_path_base_working(generated_dir + "output")
    };
    x.include_dirs += add_prefix("repo/", {
                        ".",
                        "asm",
                        "disasm",
                        "include",
                        "output",
                        "x86"});
    x.defines = {
        "HAVE_CONFIG_H", "HAVE_STDBOOL_H=1", "_CRT_NONSTDC_NO_WARNINGS"
    };
    x.srcs = add_prefix("repo/", nasm_repo_sources);
    for (const auto &source : nasm_generated_sources)
        x.srcs += {cgn::make_path_base_working(generated_dir + source)};
    x.add_dep("@third_party//zlib", cxx::private_dep);

    // Configure selects GNU typeof support for this source release.
    if (x.cfg["cxx_toolchain"] == "gcc" || x.cfg["cxx_toolchain"] == "llvm" ||
        x.cfg["cxx_toolchain"] == "xcode")
        x.cflags = {"-std=gnu17"};

    if (x.cfg["cxx_toolchain"] == "llvm" || x.cfg["cxx_toolchain"] == "xcode") {
        x.cflags += {
        // # The inline functions in NASM's headers flag this.
        "-Wno-unused-function",

        // # NASM writes nasm_assert(!"some string literal").
        "-Wno-string-conversion",

        // # NASM sometimes redefines macros from its config.h.
        "-Wno-macro-redefined",

        // # NASM sometimes compares enums to unsigned integers.
        "-Wno-sign-compare",

        // # NASM sometimes return null from nonnull.
        "-Wno-nonnull",

        // # NASM sometimes uses uninitialized values.
        "-Wno-uninitialized",

        // # NASM sometimes set variables but doesn't use them.
        "-Wno-unused-but-set-variable",

        // # NASM undefines __STRICT_ANSI__
        "-Wno-builtin-macro-redefined",
      };
    }
    else if (x.cfg["cxx_toolchain"] == "msvc") {
        x.cflags = {
            // # NASM sometimes redefines macros from its config.h.
            "/wd4005",  //# macro redefinition

            // # NASM sometimes compares enums to unsigned integers.
            "/wd4018",  //# sign compare

            // # char VS const char mismatch.
            "/wd4028",  //# formal parameter 1 different from declaration.

            // # NASM comment: Uninitialized -> all zero by C spec
            // # Or sometimes one const struct is forward declared for no reason.
            "/wd4132",  //# const object should be initialized

            // # NASM uses "(-x) & 0xFF" pattern to negate byte.
            "/wd4146",  //# unary minus operator applied to unsigned type

            // asm\nasm.c(1018) : error C4703: potentially uninitialized local pointer variable 'param' used
            "/wd4703", 
        };
    }
}
