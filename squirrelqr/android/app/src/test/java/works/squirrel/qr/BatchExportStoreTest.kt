package works.squirrel.qr

import java.io.File
import java.util.concurrent.TimeUnit
import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertNotEquals
import org.junit.Assert.assertTrue
import org.junit.Rule
import org.junit.Test
import org.junit.rules.TemporaryFolder

class BatchExportStoreTest {
    @get:Rule val cache = TemporaryFolder()

    @Test fun repeatedExportsKeepDistinctPathsAndTheirOriginalText() {
        val store = BatchExportStore(cache.root)
        val first = store.write("alpha", BatchExportStore.TEXT_FILE)
        val second = store.write("beta", BatchExportStore.TEXT_FILE)
        val csv = store.write("item\ngamma\n", BatchExportStore.CSV_FILE)

        assertNotEquals(first.canonicalPath, second.canonicalPath)
        assertEquals(first.name, second.name)
        assertEquals("alpha", first.readText())
        assertEquals("beta", second.readText())
        assertEquals("squirrelqr-batch.csv", csv.name)
        assertEquals("item\ngamma\n", csv.readText())
    }

    @Test fun cleanupRemovesOnlyOldBatchExports() {
        val store = BatchExportStore(cache.root)
        val old = System.currentTimeMillis() - TimeUnit.DAYS.toMillis(8)
        val expired = store.write("expired", BatchExportStore.CSV_FILE)
        assertTrue(expired.parentFile!!.setLastModified(old))
        val recent = store.write("recent", BatchExportStore.TEXT_FILE)
        val shared = File(cache.root, "shared")
        val legacy = File(shared, BatchExportStore.CSV_FILE).apply {
            writeText("legacy")
            assertTrue(setLastModified(old))
        }
        val qrImage = File(shared, "qr-image.png").apply {
            writeText("placeholder")
            assertTrue(setLastModified(old))
        }

        val next = store.write("next", BatchExportStore.CSV_FILE)

        assertFalse(expired.exists())
        assertFalse(legacy.exists())
        assertEquals("recent", recent.readText())
        assertEquals("placeholder", qrImage.readText())
        assertEquals("next", next.readText())
    }
}
