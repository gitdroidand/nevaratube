package org.nevara.tube

import android.app.Activity
import android.content.Context
import android.content.Intent
import android.net.Uri
import android.os.Build
import android.os.Environment
import android.widget.Toast
import android.provider.Settings
import androidx.core.content.ContextCompat
import java.io.File

/** Android-only services called from C++ (platform/impl/android/services_android.cpp). */
object Bridge {
    private const val REQUEST_COOKIES = 2047
    private const val PREFS = "nevara_private_settings"
    private const val COOKIES_PATH = "cookies_path"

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

    /** Opens the Android system document picker; the selected file is copied into private app storage. */
    @JvmStatic
    fun openCookiesPicker() {
        val act = activity ?: return
        act.runOnUiThread {
            val intent = Intent(Intent.ACTION_OPEN_DOCUMENT).apply {
                addCategory(Intent.CATEGORY_OPENABLE)
                type = "*/*"
                addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION)
            }
            act.startActivityForResult(intent, REQUEST_COOKIES)
        }
    }

    /** Called by NevaraActivity after the system document picker returns. */
    @JvmStatic
    fun onCookiesPickerResult(requestCode: Int, resultCode: Int, data: Intent?) {
        if (requestCode != REQUEST_COOKIES || resultCode != Activity.RESULT_OK || data?.data == null) return
        val ctx = appContext ?: return
        try {
            val directory = File(ctx.filesDir, "cookies")
            if (!directory.exists() && !directory.mkdirs()) return
            val destination = File(directory, "cookies.txt")
            val temporary = File(directory, "cookies.txt.tmp")
            val input = ctx.contentResolver.openInputStream(data.data!!) ?: return
            input.use { source -> temporary.outputStream().use { target -> source.copyTo(target) } }

            // Accept Netscape cookie files only; never log or expose their contents.
            val valid = temporary.bufferedReader(Charsets.UTF_8).useLines { lines ->
                var hasCookie = false
                lines.take(20000).forEach { line ->
                    val cookieLine = if (line.startsWith("#HttpOnly_")) line.removePrefix("#HttpOnly_") else line
                    if (cookieLine.isNotBlank() && (!cookieLine.startsWith("#") || line.startsWith("#HttpOnly_"))) {
                        if (cookieLine.split('\t').size >= 7) hasCookie = true
                    }
                }
                hasCookie
            }
            if (!valid || temporary.length() == 0L) {
                temporary.delete()
                Toast.makeText(ctx, "Invalid cookies.txt format", Toast.LENGTH_LONG).show()
                return
            }
            if (destination.exists()) destination.delete()
            if (!temporary.renameTo(destination)) {
                temporary.copyTo(destination, overwrite = true)
                temporary.delete()
            }
            ctx.getSharedPreferences(PREFS, Context.MODE_PRIVATE).edit()
                .putString(COOKIES_PATH, destination.absolutePath)
                .apply()
            Toast.makeText(ctx, "Cookies imported successfully", Toast.LENGTH_SHORT).show()
        } catch (_: Exception) {
            Toast.makeText(ctx, "Could not import cookies.txt", Toast.LENGTH_LONG).show()
            // Keep the previous cookie file and avoid leaking sensitive data to logs.
        }
    }

    @JvmStatic
    fun removeCookies(): Boolean {
        val ctx = appContext ?: return false
        val prefs = ctx.getSharedPreferences(PREFS, Context.MODE_PRIVATE)
        val path = prefs.getString(COOKIES_PATH, null)
        val removed = path == null || !File(path).exists() || File(path).delete()
        if (removed) prefs.edit().remove(COOKIES_PATH).apply()
        return removed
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