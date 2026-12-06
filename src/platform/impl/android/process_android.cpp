// IProcess for Android: there is no usable fork/exec for Python tools, so the Kotlin Engine
// (youtubedl-android: embedded Python + yt-dlp + ffmpeg) runs them and streams lines back via JNI.
#include <jni.h>

#include <atomic>
#include <chrono>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <string_view>
#include <thread>
#include <vector>

#include "platform/api/platform.h"
#include "platform/impl/android/jni_bridge.h"

namespace {

std::mutex g_sinkMutex;
std::map<jlong, const nt::IProcess::LineHandler*> g_sinks;
std::atomic<jlong> g_nextSink{1};

std::string toUtf8(JNIEnv* env, jstring s) {
    if (!s) return {};
    const char* c = env->GetStringUTFChars(s, nullptr);
    std::string out = c ? c : "";
    if (c) env->ReleaseStringUTFChars(s, c);
    return out;
}

}  // namespace

// Called by Kotlin for every output line of a running tool.
extern "C" JNIEXPORT void JNICALL Java_org_nevara_tube_Engine_nativeOnLine(JNIEnv* env, jclass,
                                                                         jlong sinkId, jstring line) {
    const std::string text = toUtf8(env, line);
    const nt::IProcess::LineHandler* handler = nullptr;
    {
        std::lock_guard lk(g_sinkMutex);
        auto it = g_sinks.find(sinkId);
        if (it != g_sinks.end()) handler = it->second;
    }
    if (handler && *handler) (*handler)(text);
}

namespace nt::platform {
namespace {

class AndroidProcess final : public IProcess {
public:
    int run(const std::string& program, const std::vector<std::string>& args,
            const LineHandler& onLine, const std::atomic<bool>* cancel) override {
        if (!android::ready()) return kSpawnFailed;
        android::ScopedEnv scoped;
        JNIEnv* env = scoped.get();
        if (!env) return kSpawnFailed;

        jmethodID runId = env->GetStaticMethodID(android::engineClass(), "run",
                                                 "([Ljava/lang/String;JLjava/lang/String;)I");
        jmethodID cancelId = env->GetStaticMethodID(android::engineClass(), "cancel",
                                                    "(Ljava/lang/String;)V");
        if (!runId || !cancelId) return kSpawnFailed;

        jclass stringClass = env->FindClass("java/lang/String");
        jobjectArray argv = env->NewObjectArray(static_cast<jsize>(args.size() + 1), stringClass, nullptr);
        env->SetObjectArrayElement(argv, 0, env->NewStringUTF(program.c_str()));
        for (std::size_t i = 0; i < args.size(); ++i)
            env->SetObjectArrayElement(argv, static_cast<jsize>(i + 1), env->NewStringUTF(args[i].c_str()));

        const jlong sinkId = g_nextSink++;
        const std::string procId = "nt-" + std::to_string(sinkId);
        jstring jProcId = env->NewStringUTF(procId.c_str());
        {
            std::lock_guard lk(g_sinkMutex);
            g_sinks[sinkId] = &onLine;
        }

        // Watcher: forwards the cancel flag to Engine.cancel(processId) while run() blocks.
        std::atomic<bool> finished{false};
        std::atomic<bool> cancelled{false};
        std::thread watcher([&] {
            if (!cancel) return;
            while (!finished.load()) {
                if (cancel->load()) {
                    android::ScopedEnv w;
                    if (w) {
                        jstring id = w.get()->NewStringUTF(procId.c_str());
                        w.get()->CallStaticVoidMethod(android::engineClass(), cancelId, id);
                        w.get()->DeleteLocalRef(id);
                    }
                    cancelled = true;
                    return;
                }
                std::this_thread::sleep_for(std::chrono::milliseconds(100));
            }
        });

        const jint rc = env->CallStaticIntMethod(android::engineClass(), runId, argv, sinkId, jProcId);
        finished = true;
        watcher.join();
        {
            std::lock_guard lk(g_sinkMutex);
            g_sinks.erase(sinkId);
        }
        if (env->ExceptionCheck()) {
            env->ExceptionClear();
            return cancelled ? kCancelled : kSpawnFailed;
        }
        env->DeleteLocalRef(argv);
        env->DeleteLocalRef(jProcId);
        if (cancelled) return kCancelled;
        return static_cast<int>(rc);
    }
};

}  // namespace

std::unique_ptr<IProcess> createProcess() { return std::make_unique<AndroidProcess>(); }

}  // namespace nt::platform
