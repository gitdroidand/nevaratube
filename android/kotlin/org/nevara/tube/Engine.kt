package org.nevara.tube

import android.content.Context
import android.util.Log
import com.yausername.youtubedl_android.YoutubeDL
import com.yausername.youtubedl_android.YoutubeDLRequest
import com.yausername.ffmpeg.FFmpeg

/**
 * Runs yt-dlp (embedded Python + ffmpeg via youtubedl-android) on behalf of the C++ core.
 * The core calls [run] through JNI and receives every output line via [nativeOnLine].
 */
object Engine {
    private const val TAG = "NevaraEngine"
    @Volatile private var ready = false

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
        } catch (t: Throwable) {
            Log.e(TAG, "engine init failed", t)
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
                emit(YoutubeDL.getInstance().version(null) ?: "unknown"); 0
            } catch (t: Throwable) { 1 }
        }
        if (args.isEmpty()) return 1

        // The last argument is the URL; the rest are options (flag, or flag + value).
        val url = args.last()
        val request = YoutubeDLRequest(url)
        val opts = args.dropLast(1)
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
