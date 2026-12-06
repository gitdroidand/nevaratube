#include <jni.h>

#include <memory>
#include <string>

#include "platform/api/platform.h"
#include "platform/impl/android/jni_bridge.h"

namespace nt::platform {
namespace {

class AndroidServices final : public IPlatformServices {
public:
    bool isMobile() const override { return true; }
    bool needsStoragePermission() const override { return true; }

    bool hasStoragePermission() const override {
        if (!android::ready()) return false;
        android::ScopedEnv s;
        if (!s) return false;
        JNIEnv* env = s.get();
        jmethodID m = env->GetStaticMethodID(android::bridgeClass(), "hasAllFilesAccess", "()Z");
        if (!m) return false;
        const jboolean r = env->CallStaticBooleanMethod(android::bridgeClass(), m);
        if (env->ExceptionCheck()) { env->ExceptionClear(); return false; }
        return r == JNI_TRUE;
    }

    void requestStoragePermission() override {
        if (!android::ready()) return;
        android::ScopedEnv s;
        if (!s) return;
        JNIEnv* env = s.get();
        jmethodID m = env->GetStaticMethodID(android::bridgeClass(), "requestAllFilesAccess", "()V");
        if (m) env->CallStaticVoidMethod(android::bridgeClass(), m);
        if (env->ExceptionCheck()) env->ExceptionClear();
    }

    void setBackgroundActive(bool active, const std::string& text) override {
        if (!android::ready()) return;
        android::ScopedEnv s;
        if (!s) return;
        JNIEnv* env = s.get();
        jmethodID m = env->GetStaticMethodID(android::bridgeClass(), "setBackground", "(ZLjava/lang/String;)V");
        if (!m) return;
        jstring t = env->NewStringUTF(text.c_str());
        env->CallStaticVoidMethod(android::bridgeClass(), m, static_cast<jboolean>(active), t);
        env->DeleteLocalRef(t);
        if (env->ExceptionCheck()) env->ExceptionClear();
    }
};

}  // namespace

std::unique_ptr<IPlatformServices> createServices() { return std::make_unique<AndroidServices>(); }

}  // namespace nt::platform
