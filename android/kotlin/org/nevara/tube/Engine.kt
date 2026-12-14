package org.nevara.tube

import android.content.Context
import android.util.Log
import java.util.concurrent.CountDownLatch
import java.util.concurrent.TimeUnit
import com.yausername.youtubedl_android.YoutubeDL
import com.yausername.youtubedl_android.YoutubeDLRequest
import com.yausername.ffmpeg.FFmpeg

/**
 * Runs yt-dlp (embedded Python + ffmpeg via youtubedl-android) on behalf of the C++ core.
 * The core calls [run] through JNI and receives every output line via [nativeOnLine].
 */
object Engine {
    private const val TAG = "NevaraEngine"
    private const val PREFS = "nevara_private_settings"
    private const val COOKIES_PATH = "cookies_path"
    @Volatile private var ready = false
    @Volatile private var initError: String? = null
    private val initFinished = CountDownLatch(1)

    // Implemented in C++ (platform/impl/android).
    @JvmStatic external fun nativeInit()
    @JvmStatic external fun nativeOnLine(sinkId: Long, line: String)

    /** Call once from a background thread at startup. */
    @JvmStatic
    @Synchronized
    fun init(context: Context) {
        if (ready) return
        try {
            YoutubeDL.getInstance().init(context.applicationContext)
            FFmpeg.getInstance().init(context.applicationContext)
            ready = true
            initError = null
        } catch (t: Throwable) {
            initError = t.message ?: t.javaClass.simpleName
            Log.e(TAG, "engine init failed", t)
        } finally {
            initFinished.countDown()
        }
    }

    /**
     * args[0] is the program name ("yt-dlp" or "ffmpeg"), the rest are its arguments.
     * Returns the process exit code (0 = success).
     */
    @JvmStatic
    fun run(args: Array<String>, sinkId: Long, processId: String): Int {
        if (args.isEmpty()) return 1
        val emit = { line: String -> nativeOnLine(sinkId, line) }

        // AppController checks tools at startup; wait for asynchronous engine initialization.
        if (!ready && !initFinished.await(60, TimeUnit.SECONDS)) {
            emit("ERROR: engine initialization timed out")
            return 1
        }
        if (!ready) {
            emit("ERROR: engine initialization failed: " + (initError ?: "unknown error"))
            return 1
        }

        return when (args[0]) {
            "ffmpeg" -> {
                // ffmpeg is bundled and driven by yt-dlp itself; report it as available.
                if (ready) { emit("ffmpeg version bundled"); 0 } else 1
            }
            "yt-dlp" -> runYtDlp(args.drop(1), emit, processId)
            else -> 1
        }
    }

    private fun runYtDlp(args: List<String>, emit: (String) -> Unit, processId: String): Int {
        if (!ready) { emit("ERROR: engine is not ready yet"); return 1 }

        if (args.size == 1 && args[0] == "--version") {
            return try {
                // Run the bundled yt-dlp script through embedded Python. The library's
                // version(context) reads updater metadata, not the bundled script itself.
                val request = YoutubeDLRequest("https://example.com").addOption("--version")
                val response = YoutubeDL.getInstance().execute(request, processId)
                if (response.exitCode != 0) {
                    emit("ERROR: yt-dlp version check exited with " + response.exitCode)
                    if (response.err.isNotBlank()) emit(response.err.trim())
                    return response.exitCode
                }
                val version = response.out.lineSequence().map { it.trim() }
                    .firstOrNull { it.isNotEmpty() }
                if (version.isNullOrBlank()) {
                    emit("ERROR: yt-dlp returned an empty version")
                    if (response.err.isNotBlank()) emit(response.err.trim())
                    return 1
                }
                emit(version)
                0
            } catch (t: Throwable) {
                Log.e(TAG, "yt-dlp version check failed", t)
                emit("ERROR: yt-dlp version check failed: " + (t.message ?: t.javaClass.simpleName))
                1
            }
        }
        if (args.isEmpty()) return 1

        // Inject the privately stored cookie jar for metadata extraction and downloads.
        // Explicit --cookies arguments supplied by the caller always take precedence.
        val context = Bridge.appContext
        val cookiePath = context?.getSharedPreferences(PREFS, Context.MODE_PRIVATE)
            ?.getString(COOKIES_PATH, null)
        val effectiveArgs = args.toMutableList()
        if (!cookiePath.isNullOrBlank() &&
            effectiveArgs.none { it == "--cookies" || it.startsWith("--cookies=") }) {
            effectiveArgs.add(0, "--cookies")
            effectiveArgs.add(1, cookiePath)
        }

        // The last argument is the URL; the rest are options (flag, or flag + value).
        val url = effectiveArgs.last()
        val request = YoutubeDLRequest(url)
        val opts = effectiveArgs.dropLast(1)
        var i = 0
        while (i < opts.size) {
            val flag = opts[i]
            val next = opts.getOrNull(i + 1)
            if (flag.startsWith("-") && next != null && !next.startsWith("-")) {
                request.addOption(flag, next)
                i += 2
            } else {
                request.addOption(flag)
                i += 1
            }
        }

        return try {
            YoutubeDL.getInstance().execute(request, processId) { _, _, line ->
                line.lineSequence().filter { it.isNotEmpty() }.forEach(emit)
            }
            0
        } catch (t: Throwable) {
            // Cancelled runs also end up here; the C++ side knows from its own cancel flag.
            emit("ERROR: " + (t.message ?: t.javaClass.simpleName))
            1
        }
    }

    @JvmStatic
    fun cancel(processId: String) {
        try { YoutubeDL.getInstance().destroyProcessById(processId) } catch (_: Throwable) {}
    }
}