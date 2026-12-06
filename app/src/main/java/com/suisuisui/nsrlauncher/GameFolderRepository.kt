package com.suisuisui.nsrlauncher

import android.content.Context
import android.net.Uri
import androidx.documentfile.provider.DocumentFile
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.withContext
import java.util.ArrayDeque

class GameFolderRepository(context: Context) {
    private val appContext = context.applicationContext

    suspend fun scan(folderUri: Uri): GameScanResult = withContext(Dispatchers.IO) {
        val root = DocumentFile.fromTreeUri(appContext, folderUri)
            ?: throw IllegalStateException("Folder game tidak dapat dibuka.")
        if (!root.isDirectory || !root.canRead()) {
            throw SecurityException("Folder game tidak memiliki izin baca.")
        }

        data class PendingDirectory(val directory: DocumentFile, val depth: Int, val prefix: String)

        val queue = ArrayDeque<PendingDirectory>()
        queue.add(PendingDirectory(root, 0, ""))
        val found = mutableListOf<GameExecutable>()
        var directoriesVisited = 0
        var entriesInspected = 0
        var truncated = false

        while (queue.isNotEmpty()) {
            if (directoriesVisited >= MAX_DIRECTORIES || entriesInspected >= MAX_ENTRIES ||
                found.size >= MAX_EXECUTABLES
            ) {
                truncated = true
                break
            }

            val current = queue.removeFirst()
            if (current.depth > MAX_DEPTH) {
                truncated = true
                continue
            }

            val children = try {
                current.directory.listFiles()
            } catch (error: SecurityException) {
                throw SecurityException("Izin baca folder dicabut saat pemindaian.", error)
            } catch (error: IllegalStateException) {
                throw IllegalStateException("Folder tidak lagi tersedia.", error)
            }

            directoriesVisited++
            for (child in children) {
                if (entriesInspected >= MAX_ENTRIES || found.size >= MAX_EXECUTABLES) {
                    truncated = true
                    break
                }
                entriesInspected++

                val name = child.name ?: continue
                val relativePath = if (current.prefix.isEmpty()) name else "${current.prefix}/$name"

                when {
                    child.isFile && name.endsWith(".exe", ignoreCase = true) -> {
                        found += GameExecutable(name, child.uri, relativePath)
                    }
                    child.isDirectory && current.depth < MAX_DEPTH -> {
                        queue.addLast(PendingDirectory(child, current.depth + 1, relativePath))
                    }
                    child.isDirectory -> truncated = true
                }
            }
        }

        GameScanResult(
            executables = found.sortedBy { it.relativePath.lowercase() },
            directoriesVisited = directoriesVisited,
            entriesInspected = entriesInspected,
            truncated = truncated
        )
    }

    private companion object {
        const val MAX_DEPTH = 5
        const val MAX_DIRECTORIES = 256
        const val MAX_ENTRIES = 10_000
        const val MAX_EXECUTABLES = 100
    }
}
