#include <cgn>

// Thrift 0.25.0
git("thrift.git", x) {
    x.repo = "https://github.com/apache/thrift.git";
    x.commit_id = "27e8a425ffb498e190df3a12e239326bf5ba9ed6";
    x.dest_dir = "repo";
}

shell_script("_prep_thrift_compiler", x) {
    x.add_dep(":thrift.git", x.cfg);
    cgn::CGNTargetMaker *mk = x.opt->confirm();
    if (!mk)
        return;

    auto path = [&](cgn::CGNPath p) {
        return api.rebase_path(p, "", mk);
    };
    const cgn::CGNPath out_dir = cgn::make_path_base_out("src/thrift");
    x.worker.append_cmd({"mkdir", "-p", path(out_dir)});
    x.worker.append_cmd({
        "flex", "-o", path(cgn::make_path_base_out("src/thrift/thriftl.cc")),
        path(cgn::make_path_base_script("repo/compiler/cpp/src/thrift/thriftl.ll"))
    });
    x.worker.append_cmd({
        "bison", "-y", "-o", path(cgn::make_path_base_out("src/thrift/thrifty.cc")),
        "--defines=" + path(cgn::make_path_base_out("src/thrift/thrifty.hh")),
        path(cgn::make_path_base_script("repo/compiler/cpp/src/thrift/thrifty.yy"))
    });

    x.extra_watch_files = {
        cgn::make_path_base_script("repo/compiler/cpp/src/thrift/thriftl.ll"),
        cgn::make_path_base_script("repo/compiler/cpp/src/thrift/thrifty.yy")
    };
    x.script_outputs = {
        cgn::make_path_base_out("src/thrift/thriftl.cc"), 
        cgn::make_path_base_out("src/thrift/thrifty.cc"),
        cgn::make_path_base_out("src/thrift/thrifty.hh"),
    };
    x.analysis_outputs = {cgn::make_path_base_out("src")};
}

// it depends on bison and flex
// for Unix: using OS internal
// for Windows: using @third_party//winbisonflex (todo)
cxx_executable("compiler", x) {
    const std::string SRCP = "repo/compiler/cpp/";
    cgn::CGNTarget src1 = x.add_dep(":_prep_thrift_compiler", cxx::order_dep);
    std::string src1base = src1.outputs[0] + "/";
    x.srcs += {
        cgn::make_path_base_working(src1base + "thrift/thriftl.cc"),
        cgn::make_path_base_working(src1base + "thrift/thrifty.cc"),
        cgn::make_path_base_script(SRCP + "src/thrift/generate/*.cc"),
        cgn::make_path_base_script(SRCP + "src/thrift/parse/*.cc"),
        cgn::make_path_base_script(SRCP + "src/thrift/audit/t_audit.cpp"),
        cgn::make_path_base_script(SRCP + "src/thrift/common.cc"),
        cgn::make_path_base_script(SRCP + "src/thrift/main.cc"),
    };
    x.include_dirs = {cgn::make_path_base_script(SRCP + "src"), 
                      cgn::make_path_base_working(src1base)};
}

alias("host_compiler", x) {
    x.actual_label = ":compiler";
    x.load_named_config("host_release");
}

static std::vector<std::string> add_prefix(const std::string &prefix, std::vector<std::string> ls)
{
    for (auto &it : ls)
        it = prefix + it;
    return ls;
}

cxx_static("thrift", x) {
    std::vector<std::string> thriftcpp_SOURCES = {
        "src/thrift/TApplicationException.cpp",
        "src/thrift/TOutput.cpp",
        "src/thrift/TUuid.cpp",
        "src/thrift/async/TAsyncChannel.cpp",
        "src/thrift/async/TAsyncProtocolProcessor.cpp",
        "src/thrift/async/TConcurrentClientSyncInfo.cpp",
        "src/thrift/concurrency/ThreadManager.cpp",
        "src/thrift/concurrency/TimerManager.cpp",
        "src/thrift/processor/PeekProcessor.cpp",
        "src/thrift/protocol/TBase64Utils.cpp",
        "src/thrift/protocol/TDebugProtocol.cpp",
        "src/thrift/protocol/TJSONProtocol.cpp",
        "src/thrift/protocol/TMultiplexedProtocol.cpp",
        "src/thrift/protocol/TProtocol.cpp",
        "src/thrift/transport/TTransportException.cpp",
        "src/thrift/transport/TFDTransport.cpp",
        "src/thrift/transport/TSimpleFileTransport.cpp",
        "src/thrift/transport/THttpTransport.cpp",
        "src/thrift/transport/THttpClient.cpp",
        "src/thrift/transport/THttpServer.cpp",
        "src/thrift/transport/TSocket.cpp",
        "src/thrift/transport/TSocketPool.cpp",
        "src/thrift/transport/TServerSocket.cpp",
        "src/thrift/transport/TTransportUtils.cpp",
        "src/thrift/transport/TBufferTransports.cpp",
        "src/thrift/transport/SocketCommon.cpp",
        "src/thrift/server/TConnectedClient.cpp",
        "src/thrift/server/TServerFramework.cpp",
        "src/thrift/server/TSimpleServer.cpp",
        "src/thrift/server/TThreadPoolServer.cpp",
        "src/thrift/server/TThreadedServer.cpp",

        // IF not WINCE
        "src/thrift/transport/TPipe.cpp",
        "src/thrift/transport/TPipeServer.cpp",
        "src/thrift/transport/TFileTransport.cpp",
    };

    if (x.cfg["os"] == "win")
        thriftcpp_SOURCES += {
            "src/thrift/windows/TWinsockSingleton.cpp",
            "src/thrift/windows/SocketPair.cpp",
            "src/thrift/windows/GetTimeOfDay.cpp",
            "src/thrift/windows/WinFcntl.cpp",

            // IF not WINCE
            "src/thrift/windows/OverlappedSubmissionThread.cpp"
        };
    else
        thriftcpp_SOURCES += {
            "src/thrift/VirtualProfiling.cpp",
            "src/thrift/server/TServer.cpp"
        };
    
    // openssl dependency
    if (0) {
        x.add_dep("@third_party//openssl", cxx::private_dep);
        thriftcpp_SOURCES += {
            "src/thrift/transport/TSSLSocket.cpp",
            "src/thrift/transport/TSSLServerSocket.cpp",
            "src/thrift/transport/TWebSocketServer.h",
            "src/thrift/transport/TWebSocketServer.cpp"
        };
    }

    std::vector<std::string> thriftcpp_threads_SOURCES = {
        "src/thrift/concurrency/ThreadFactory.cpp",
        "src/thrift/concurrency/Thread.cpp",
        "src/thrift/concurrency/Monitor.cpp",
        "src/thrift/concurrency/Mutex.cpp"
    };

    x.srcs = add_prefix("repo/lib/cpp/", thriftcpp_SOURCES + thriftcpp_threads_SOURCES);
    for (auto &source : x.srcs) {
        if (source.to_string().find("src/thrift/TUuid.cpp") != std::string::npos)
            source = cgn::make_path_base_script("tuuid_no_boost.cpp");
    }
    x.defines = {"THRIFT_STATIC_DEFINE"};
    x.include_dirs = {
        "boost_shim", "repo/lib/cpp/src",
        x.cfg["os"] == "mac" ? "configured_include_mac" : "configured_include_rhel"
    };
}

cxx_static("thriftz", x) {
    std::vector<std::string> thriftcppz_SOURCES = {
        "src/thrift/transport/TZlibTransport.cpp",
        "src/thrift/protocol/THeaderProtocol.cpp",
        "src/thrift/transport/THeaderTransport.cpp"
    };
    x.srcs = add_prefix("repo/lib/cpp/", thriftcppz_SOURCES);
    x.include_dirs = {
        "boost_shim", "repo/lib/cpp/src",
        x.cfg["os"] == "mac" ? "configured_include_mac" : "configured_include_rhel"
    };
    x.add_dep("@third_party//zlib", cxx::private_dep);
}
