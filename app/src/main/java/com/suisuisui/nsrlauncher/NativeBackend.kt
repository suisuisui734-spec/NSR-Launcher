package com.suisuisui.nsrlauncher

internal object NativeBackend {
    init { System.loadLibrary("nsr_native") }
    @JvmStatic private external fun nativeBackendVersion(): String
    fun version(): String = nativeBackendVersion()
}
