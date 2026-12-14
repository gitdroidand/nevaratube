package org.nevara.tube

import android.Manifest
import android.content.Intent
import android.content.pm.PackageManager
import android.os.Build
import android.os.Bundle
import org.qtproject.qt.android.bindings.QtActivity

/**
 * Qt activity with a thin Kotlin layer: runtime permissions, the download engine and the bridge
 * used by the C++ core. All UI is Qt Quick.
 */
class NevaraActivity : QtActivity() {
    override fun onCreate(savedInstanceState: Bundle?) {
        Bridge.activity = this
        Bridge.appContext = applicationContext
        super.onCreate(savedInstanceState)

        // Let the native side cache the JVM and the Kotlin classes (must run on a Java thread).
        Engine.nativeInit()

        // Start Python + yt-dlp + ffmpeg off the UI thread.
        Thread({ Engine.init(applicationContext) }, "nevara-engine-init").start()

        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.TIRAMISU &&
            checkSelfPermission(Manifest.permission.POST_NOTIFICATIONS) != PackageManager.PERMISSION_GRANTED
        ) {
            requestPermissions(arrayOf(Manifest.permission.POST_NOTIFICATIONS), 1002)
        }
    }

    @Deprecated("Deprecated in Android API, retained for compatibility with QtActivity")
    override fun onActivityResult(requestCode: Int, resultCode: Int, data: Intent?) {
        super.onActivityResult(requestCode, resultCode, data)
        Bridge.onCookiesPickerResult(requestCode, resultCode, data)
    }

    override fun onDestroy() {
        if (Bridge.activity === this) Bridge.activity = null
        super.onDestroy()
    }
}