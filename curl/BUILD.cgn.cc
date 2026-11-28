#include <cgn>

// curl 8.23.0
git("curl.git", x) {
    x.repo = "https://github.com/curl/curl.git";
    x.commit_id = "3163ec065643ba20709f190111f42c3e1fe95273";
    x.dest_dir = "repo";
    x.post_script.cwd = "repo";
    x.post_script.command = {
        "git", "apply", "../boringssl-asn1-string-length.patch"
    };
}

namespace {

const std::vector<std::string> curl_library_sources = {
    "repo/lib/*.c",
    "repo/lib/curlx/*.c",
    "repo/lib/vauth/*.c",
    "repo/lib/vdns/*.c",
    "repo/lib/vquic/*.c",
    "repo/lib/vssh/*.c",
    "repo/lib/vtls/*.c",
};

const std::vector<std::string> curl_tool_sources = {
    "repo/src/config2setopts.c", "repo/src/slist_wc.c",
    "repo/src/terminal.c", "repo/src/tool_cb_dbg.c",
    "repo/src/tool_cb_hdr.c", "repo/src/tool_cb_prg.c",
    "repo/src/tool_cb_rea.c", "repo/src/tool_cb_see.c",
    "repo/src/tool_cb_soc.c", "repo/src/tool_cb_wrt.c",
    "repo/src/tool_cfgable.c", "repo/src/tool_dirhie.c",
    "repo/src/tool_doswin.c", "repo/src/tool_easysrc.c",
    "repo/src/tool_filetime.c", "repo/src/tool_findfile.c",
    "repo/src/tool_formparse.c", "repo/src/tool_getparam.c",
    "repo/src/tool_getpass.c", "repo/src/tool_help.c",
    "repo/src/tool_helpers.c", "repo/src/tool_ipfs.c",
    "repo/src/tool_libinfo.c", "repo/src/tool_listhelp.c",
    "repo/src/tool_main.c", "repo/src/tool_msgs.c",
    "repo/src/tool_operate.c", "repo/src/tool_operhlp.c",
    "repo/src/tool_paramhlp.c", "repo/src/tool_parsecfg.c",
    "repo/src/tool_progress.c", "repo/src/tool_setopt.c",
    "repo/src/tool_ssls.c", "repo/src/tool_stderr.c",
    "repo/src/tool_urlglob.c", "repo/src/tool_util.c",
    "repo/src/tool_vms.c", "repo/src/tool_writeout.c",
    "repo/src/tool_writeout_json.c", "repo/src/tool_xattr.c",
    "repo/src/toolx/tool_time.c", "repo/src/var.c",
    "repo/lib/curlx/base64.c", "repo/lib/curlx/basename.c",
    "repo/lib/curlx/dynbuf.c", "repo/lib/curlx/win32-fopen.c",
    "repo/lib/curlx/multibyte.c", "repo/lib/curlx/nonblock.c",
    "repo/lib/curlx/strcopy.c", "repo/lib/curlx/strdup.c",
    "repo/lib/curlx/strerr.c", "repo/lib/curlx/strparse.c",
    "repo/lib/curlx/timediff.c", "repo/lib/curlx/timeval.c",
    "repo/lib/curlx/version_win32.c", "repo/lib/curlx/wait.c",
    "repo/lib/curlx/warnless.c", "repo/lib/curlx/winapi.c",
};

// curl normally generates curl_config.h after probing the host. These are the
// equivalent capabilities for the supported native toolchains, expressed as
// target settings so no configure or CMake step is needed.
void apply_platform_config(cxx::CxxContext &x) {
    x.defines += {
        "CURL_DISABLE_LDAP", "CURL_DISABLE_LDAPS", "USE_IPV6",
        "SIZEOF_INT=4", "SIZEOF_CURL_OFF_T=8", "STDC_HEADERS",
    };

    if (x.cfg["os"] == "win") {
        x.defines += {
            "USE_OPENSSL", "WIN32_LEAN_AND_MEAN", "NOMINMAX",
            "CURL_OS=\"Windows\"",
        };
        x.ldflags += {"/L:ws2_32.lib", "/L:crypt32.lib", "/L:advapi32.lib"};
        return;
    }

    x.defines += {
        "USE_OPENSSL", "USE_UNIX_SOCKETS", "_FILE_OFFSET_BITS=64",
        "HAVE_ALARM", "HAVE_ARPA_INET_H", "HAVE_ATOMIC", "HAVE_BOOL_T",
        "HAVE_CLOCK_GETTIME_MONOTONIC", "HAVE_DIRENT_H", "HAVE_OPENDIR",
        "HAVE_FCNTL", "HAVE_FCNTL_H", "HAVE_FCNTL_O_NONBLOCK",
        "HAVE_FREEADDRINFO", "HAVE_FSEEKO", "HAVE_DECL_FSEEKO",
        "HAVE_GETADDRINFO", "HAVE_GETADDRINFO_THREADSAFE", "HAVE_GETEUID",
        "HAVE_GETPPID", "HAVE_GETHOSTBYNAME_R", "HAVE_GETHOSTNAME",
        "HAVE_GETIFADDRS", "HAVE_GETPEERNAME", "HAVE_GETSOCKNAME",
        "HAVE_IF_NAMETOINDEX", "HAVE_GETPWUID", "HAVE_GETPWUID_R",
        "HAVE_GETRLIMIT", "HAVE_GETTIMEOFDAY", "HAVE_GMTIME_R",
        "HAVE_IFADDRS_H", "HAVE_INET_NTOP", "HAVE_INET_PTON",
        "HAVE_SA_FAMILY_T", "HAVE_IOCTL_FIONBIO", "HAVE_IOCTL_SIOCGIFADDR",
        "HAVE_LIBGEN_H", "HAVE_LOCALE_H", "HAVE_LOCALTIME_R",
        "HAVE_SUSECONDS_T", "HAVE_NETDB_H", "HAVE_NETINET_IN_H",
        "HAVE_NETINET_TCP_H", "HAVE_NETINET_UDP_H", "HAVE_NET_IF_H",
        "HAVE_PIPE", "HAVE_POLL", "HAVE_REALPATH", "HAVE_POLL_H",
        "HAVE_PWD_H", "HAVE_RECV", "HAVE_SELECT", "HAVE_SCHED_YIELD",
        "HAVE_SEND", "HAVE_SENDMSG", "HAVE_SETLOCALE", "HAVE_SETRLIMIT",
        "HAVE_SIGACTION", "HAVE_SIGNAL", "HAVE_SIGSETJMP",
        "HAVE_SOCKADDR_IN6_SIN6_SCOPE_ID", "HAVE_SOCKET", "HAVE_SOCKETPAIR",
        "HAVE_STDATOMIC_H", "HAVE_STDBOOL_H", "HAVE_STRCASECMP",
        "HAVE_STRERROR_R", "HAVE_STRINGS_H", "HAVE_STRUCT_SOCKADDR_STORAGE",
        "HAVE_STRUCT_TIMEVAL", "HAVE_SYS_IOCTL_H", "HAVE_SYS_PARAM_H",
        "HAVE_SYS_POLL_H", "HAVE_SYS_RESOURCE_H", "HAVE_SYS_SELECT_H",
        "HAVE_SYS_TYPES_H", "HAVE_SYS_UN_H", "HAVE_TERMIOS_H",
        "HAVE_UNISTD_H", "HAVE_UTIME", "HAVE_UTIMES", "HAVE_UTIME_H",
        "HAVE_THREADS_POSIX", "USE_RESOLV_THREADED", "SIZEOF_OFF_T=8",
        "SIZEOF_CURL_SOCKET_T=4", "SIZEOF_SIZE_T=8", "SIZEOF_TIME_T=8",
    };

    if (x.cfg["os"] == "linux") {
        x.defines += {
            "_GNU_SOURCE", "HAVE_ACCEPT4", "HAVE_BASENAME", "HAVE_EVENTFD",
            "HAVE_FSETXATTR", "HAVE_FSETXATTR_5", "HAVE_GETHOSTBYNAME_R_6",
            "HAVE_GLIBC_STRERROR_R", "HAVE_LINUX_TCP_H", "HAVE_MEMRCHR",
            "HAVE_PIPE2", "HAVE_SENDMMSG", "HAVE_SYS_EVENTFD_H",
            "HAVE_TERMIO_H", "HAVE_WRITABLE_ARGV", "SIZEOF_LONG=8",
            "CURL_OS=\"Linux\"",
        };
    }
    else {
        x.defines += {
            "HAVE_POSIX_STRERROR_R", "SIZEOF_LONG=8", "CURL_OS=\"Darwin\"",
        };
        x.pub.ldflags += {
            "-framework", "CoreFoundation", "-framework", "SystemConfiguration",
        };
    }
}

void configure_libcurl_sources(cxx::CxxContext &x, bool shared) {
    x.add_dep(":curl.git", cxx::order_dep);
    x.srcs = curl_library_sources;
    x.include_dirs = {"repo/include", "repo/lib"};
    x.pub.include_dirs = {"repo/include"};
    x.defines += {"BUILDING_LIBCURL"};
    apply_platform_config(x);

    if (shared) {
        // CGN defaults to hidden ELF visibility. libcurl's generated CMake
        // config normally supplies CURL_EXTERN_SYMBOL; use default visibility
        // for the native shared build instead.
        if (x.cfg["cxx_toolchain"] != "msvc")
            x.cflags += {"-fvisibility=default"};
        x.add_dep("@third_party//boringssl:ssl_shared", cxx::inherit);
    }
    else {
        x.defines += {"CURL_STATICLIB"};
        x.pub.defines += {"CURL_STATICLIB"};
        x.add_dep("@third_party//boringssl:ssl", cxx::inherit);
    }

    if (x.cfg["cxx_toolchain"] != "msvc")
        x.cflags += {"-Wno-deprecated-declarations", "-Wno-sign-compare"};
}

} // namespace

cxx_sources("curl_static_sources", x) {
    configure_libcurl_sources(x, false);
}

cxx_sources("curl_shared_sources", x) {
    configure_libcurl_sources(x, true);
}

cxx_static("libcurl_static", x) {
    x.perferred_binary_name = x.cfg["os"] == "win" ? "libcurl.lib" : "libcurl.a";
    x.add_dep(":curl_static_sources", cxx::inherit | cxx::archive);
}

cxx_shared("libcurl_shared", x) {
    x.perferred_binary_name = x.cfg["os"] == "win" ? "libcurl.dll" :
        (x.cfg["os"] == "mac" ? "libcurl.dylib" : "libcurl.so");
    x.add_dep(":curl_shared_sources", cxx::inherit);
}

cxx_executable("curl", x) {
    x.add_dep(":curl.git", cxx::order_dep);
    x.srcs = curl_tool_sources;
    x.include_dirs = {"repo/include", "repo/lib", "repo/src"};
    apply_platform_config(x);
    // The tool intentionally compiles a subset of lib/curlx itself. Link
    // libcurl conventionally so those private helpers are not whole-archived
    // into the executable a second time.
    x.add_dep(":libcurl_static", cxx::private_dep | cxx::_no_whole);
}

alias("libcurl", x) {
    x.actual_label = ":libcurl_shared";
}
