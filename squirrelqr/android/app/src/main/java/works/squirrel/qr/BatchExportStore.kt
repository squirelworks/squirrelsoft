package works.squirrel.qr

import java.io.File
import java.nio.file.Files
import java.util.concurrent.TimeUnit

/** Each shared batch gets its own path, even when the display name is unchanged. */
internal class BatchExportStore(cacheDir: File) {
    private val shared = File(cacheDir, "shared")
    private val batches = File(shared, "batch")

    fun write(body: String, fileName: String): File {
        require(fileName == TEXT_FILE || fileName == CSV_FILE)
        Files.createDirectories(batches.toPath())
        pruneExpired()
        val directory = Files.createTempDirectory(batches.toPath(), EXPORT_PREFIX).toFile()
        val file = File(directory, fileName)
        try {
            file.writeText(body)
        } catch (error: Exception) {
            file.delete()
            directory.delete()
            throw error
        }
        return file
    }

    private fun pruneExpired() {
        val cutoff = System.currentTimeMillis() - TimeUnit.DAYS.toMillis(7)
        fun expired(file: File) = file.lastModified() in 1..cutoff

        batches.listFiles()?.forEach { directory ->
            if (directory.name.startsWith(EXPORT_PREFIX) && directory.isDirectory && expired(directory)) {
                File(directory, TEXT_FILE).delete()
                File(directory, CSV_FILE).delete()
                directory.delete()
            }
        }
        // Old app versions shared these paths directly. Never write them again.
        for (name in listOf(TEXT_FILE, CSV_FILE)) {
            val legacy = File(shared, name)
            if (legacy.isFile && expired(legacy)) legacy.delete()
        }
    }

    companion object {
        const val TEXT_FILE = "squirrelqr-batch.txt"
        const val CSV_FILE = "squirrelqr-batch.csv"
        private const val EXPORT_PREFIX = "export-"
    }
}
