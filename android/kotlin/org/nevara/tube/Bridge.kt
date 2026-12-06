package org.nevara.tube

import android.app.Activity
import android.content.Context
import android.content.Intent
import android.net.Uri
import android.os.Build
import android.os.Environment
import android.provider.Settings
import androidx.core.content.ContextCompat

/** Android-only services called from C++ (platform/impl/android/services_android.cpp). */
object Bridge {
    @Volatile var activity: Activity? = null
    @Volatile var appContext: Context? = null

    /** MANAGE_EXTERNAL_STORAGE ("All files access"); below Android 11 normal storage permission is enough. */
    @JvmStatic
    fun hasAllFilesAccess(): Boolean {
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.R) return Environment.isExternalStorageManager()
        val ctx = appContext ?: return false
        return ContextCompat.checkSelfPermission(ctx, android.Manifest.permission.WRITE_EXTERNAL_STORAGE) ==
            android.content.pm.PackageManager.PERMISSION_GRANTED
    }

    @JvmStatic
    fun requestAllFilesAccess() {
        val act = activity ?: return
        act.runOnUiThread {
            if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.R) {
                val uri = Uri.parse("package:" + act.packageName)
                try {
                    act.startActivity(Intent(Settings.ACTION_MANAGE_APP_ALL_FILES_ACCESS_PERMISSION, uri))
                } catch (_: Exception) {
                    act.startActivity(Intent(Settings.ACTION_MANAGE_ALL_FILES_ACCESS_PERMISSION))
                }
            } else {
                act.requestPermissions(
                    arrayOf(
                        android.Manifest.permission.WRITE_EXTERNAL_STORAGE,
                        android.Manifest.permission.READ_EXTERNAL_STORAGE
                    ), 1001
                )
            }
        }
    }

    /** Starts/stops the foreground service so downloads survive the app going to the background. */
    @JvmStatic
    fun setBackground(active: Boolean, text: String) {
        val ctx = appContext ?: return
        if (active) {
            val i = Intent(ctx, DownloadService::class.java).putExtra(DownloadService.EXTRA_TEXT, text)
            try { ContextCompat.startForegroundService(ctx, i) } catch (_: Exception) { /* app not allowed to start it right now */ }
        } else {
            ctx.stopService(Intent(ctx, DownloadService::class.java))
        }
    }
}
