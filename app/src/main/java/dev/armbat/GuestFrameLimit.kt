package dev.armbat

import java.io.File

/**
 * A cap on the guest's frame rate, read from plain text files on the shared
 * storage so it can be set without any UI:
 *
 *     armbat/fps.txt                 one number for every game, e.g. 30
 *     armbat/fps/<package>.txt       one number for one game; wins over fps.txt
 *
 * The number is frames per second. 0, an empty file, a missing file or anything
 * that is not a number means "no cap", which is how the container behaved
 * before. Values are clamped to 10..240. Lines starting with `#` are ignored, so
 * a file can carry a note. A change takes effect on the next launch.
 *
 * Why: a game written for the phones of its time often draws as fast as the
 * panel allows. On a 90/120 Hz panel that is far more translated guest code and
 * GPU work than the game needs, and the phone heats up for it. A cap of 30 or
 * 45 is usually the biggest single saving; 60 matches what most such games were
 * designed for. A higher cap (90, 120) only helps if the game itself renders
 * that fast and its logic is not tied to the frame rate.
 */
object GuestFrameLimit {
    private const val TAG = "Armbat"
    private const val GLOBAL_FILE = "fps.txt"
    private const val PER_APP_DIR = "fps"
    private const val MIN_FPS = 10
    private const val MAX_FPS = 240

    /** The cap for [packageName], or 0 for none. Never throws. */
    fun fps(packageName: String): Int {
        val root = runCatching { GuestStorage.root() }.getOrNull() ?: return 0
        val perApp = read(File(File(root, PER_APP_DIR), "$packageName.txt"))
        if (perApp != null) {
            return perApp
        }
        return read(File(root, GLOBAL_FILE)) ?: 0
    }

    /** The number in [file], clamped; null when the file says nothing usable. */
    private fun read(file: File): Int? {
        val text = runCatching { if (file.isFile) file.readText() else null }.getOrNull()
            ?: return null
        val line = text.lineSequence()
            .map { it.trim() }
            .firstOrNull { it.isNotEmpty() && !it.startsWith("#") }
            ?: return null
        val value = line.takeWhile { it.isDigit() }.toIntOrNull()
        if (value == null) {
            ArmbatLog.w(TAG, "frame limit: ${file.path} does not start with a number, ignored")
            return null
        }
        return if (value <= 0) 0 else value.coerceIn(MIN_FPS, MAX_FPS)
    }
}
