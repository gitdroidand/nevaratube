#include "platform/impl/android/jni_bridge.h"

#include <atomic>

namespace nt::android {
namespace {
// The Android NDK declares AttachCurrentThread(JNIEnv**, ...), desktop JDK headers use void**.
template <class VM>
auto attachThread(VM* vm, JNIEnv** env, int) -> decltype(vm->AttachCurrentThread(env, nullptr)) {
    return vm->AttachCurrentThread(env, nullptr);
}
template <class VM>
jint attachThread(VM* vm, JNIEnv** env, long) {
    return vm->AttachCurrentThread(reinterpret_cast<void**>(env), nullptr);
}

JavaVM* g_vm = nullptr;
jclass g_engine = nullptr;
jclass g_bridge = nullptr;
std::atomic<bool> g_ready{false};
}  // namespace

JavaVM* vm() { return g_vm; }
jclass engineClass() { return g_engine; }
jclass bridgeClass() { return g_bridge; }
bool ready() { return g_ready.load(); }

ScopedEnv::ScopedEnv() {
    if (!g_vm) return;
    if (g_vm->GetEnv(reinterpret_cast<void**>(&env_), JNI_VERSION_1_6) == JNI_OK) return;
    if (attachThread(g_vm, &env_, 0) == JNI_OK) {
        attached_ = true;
    } else {
        env_ = nullptr;
    }
}

ScopedEnv::~ScopedEnv() {
    if (attached_ && g_vm) g_vm->DetachCurrentThread();
}

}  // namespace nt::android

extern "C" JNIEXPORT void JNICALL Java_org_nevara_tube_Engine_nativeInit(JNIEnv* env, jclass) {
    using namespace nt::android;
    env->GetJavaVM(&g_vm);
    jclass e = env->FindClass("org/nevara/tube/Engine");
    jclass b = env->FindClass("org/nevara/tube/Bridge");
    if (!e || !b) return;
    g_engine = static_cast<jclass>(env->NewGlobalRef(e));
    g_bridge = static_cast<jclass>(env->NewGlobalRef(b));
    g_ready = true;
}
