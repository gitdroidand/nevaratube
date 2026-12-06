#pragma once
#include <jni.h>

namespace nt::android {

// Cached JVM + Kotlin classes. Filled by Engine.nativeInit() (called from NevaraActivity on a Java thread,
// because FindClass on native threads cannot see application classes).
JavaVM* vm();
jclass engineClass();   // org.nevara.tube.Engine
jclass bridgeClass();   // org.nevara.tube.Bridge
bool ready();

// RAII: attaches the calling native thread to the JVM if needed.
class ScopedEnv {
public:
    ScopedEnv();
    ~ScopedEnv();
    ScopedEnv(const ScopedEnv&) = delete;
    ScopedEnv& operator=(const ScopedEnv&) = delete;
    JNIEnv* get() const { return env_; }
    explicit operator bool() const { return env_ != nullptr; }
private:
    JNIEnv* env_ = nullptr;
    bool attached_ = false;
};

}  // namespace nt::android
