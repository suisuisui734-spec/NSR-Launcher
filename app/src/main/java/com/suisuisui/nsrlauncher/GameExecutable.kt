package com.suisuisui.nsrlauncher

import android.net.Uri

data class GameExecutable(
    val name: String,
    val uri: Uri,
    val relativePath: String
)

data class GameScanResult(
    val executables: List<GameExecutable>,
    val directoriesVisited: Int,
    val entriesInspected: Int,
    val truncated: Boolean
)
