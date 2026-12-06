#include <jni.h>
extern "C" JNIEXPORT jstring JNICALL
Java_com_suisuisui_nsrlauncher_NativeBackend_nativeBackendVersion(JNIEnv* env, jclass) {
    return env->NewStringUTF("NSR Native ARM64 recompiler core / stage 1");
}
