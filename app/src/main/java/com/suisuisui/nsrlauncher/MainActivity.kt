package com.suisuisui.nsrlauncher

import android.content.Intent
import android.net.Uri
import android.os.Bundle
import androidx.activity.ComponentActivity
import androidx.activity.compose.setContent
import androidx.activity.result.contract.ActivityResultContracts
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.lazy.LazyColumn
import androidx.compose.foundation.lazy.items
import androidx.compose.material3.Button
import androidx.compose.material3.Card
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.Surface
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.setValue
import androidx.compose.ui.Modifier
import androidx.compose.ui.unit.dp
import androidx.documentfile.provider.DocumentFile

class MainActivity : ComponentActivity() {
    private var selectedFolder by mutableStateOf<Uri?>(null)
    private var executableCandidates by mutableStateOf<List<String>>(emptyList())
    private var statusMessage by mutableStateOf("Pilih folder instalasi game untuk memulai pemeriksaan.")

    private val folderPicker = registerForActivityResult(
        ActivityResultContracts.OpenDocumentTree()
    ) { uri ->
        if (uri == null) {
            statusMessage = "Pemilihan folder dibatalkan."
            return@registerForActivityResult
        }

        val persisted = try {
            contentResolver.takePersistableUriPermission(
                uri,
                Intent.FLAG_GRANT_READ_URI_PERMISSION or Intent.FLAG_GRANT_WRITE_URI_PERMISSION
            )
            true
        } catch (_: SecurityException) {
            false
        } catch (_: IllegalArgumentException) {
            false
        }

        if (!persisted) {
            selectedFolder = null
            executableCandidates = emptyList()
            statusMessage = "Izin folder tidak dapat disimpan. Silakan pilih folder lain."
            return@registerForActivityResult
        }

        selectedFolder = uri
        inspectFolder(uri)
    }

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        setContent {
            MaterialTheme {
                Surface(modifier = Modifier.fillMaxSize()) {
                    LauncherScreen(
                        status = statusMessage,
                        folderUri = selectedFolder,
                        executables = executableCandidates,
                        onChooseFolder = { folderPicker.launch(null) }
                    )
                }
            }
        }
    }

    private fun inspectFolder(uri: Uri) {
        val root = DocumentFile.fromTreeUri(this, uri)
        if (root == null || !root.isDirectory || !root.canRead()) {
            executableCandidates = emptyList()
            statusMessage = "Folder tidak dapat dibaca atau sudah tidak tersedia."
            return
        }

        val candidates = try {
            root.listFiles()
                .asSequence()
                .filter { it.isFile && it.name?.endsWith(".exe", ignoreCase = true) == true }
                .mapNotNull { it.name }
                .sorted()
                .take(100)
                .toList()
        } catch (_: SecurityException) {
            emptyList()
        } catch (_: IllegalStateException) {
            emptyList()
        }

        executableCandidates = candidates
        statusMessage = if (candidates.isNotEmpty()) {
            "Folder terbaca. Ditemukan ${candidates.size} file EXE pada tingkat teratas."
        } else {
            "Folder terbaca, tetapi belum ditemukan file EXE pada tingkat teratas."
        }
    }
}

@Composable
private fun LauncherScreen(
    status: String,
    folderUri: Uri?,
    executables: List<String>,
    onChooseFolder: () -> Unit
) {
    Column(
        modifier = Modifier.fillMaxSize().padding(20.dp),
        verticalArrangement = Arrangement.spacedBy(14.dp)
    ) {
        Text("NSR Launcher", style = MaterialTheme.typography.headlineMedium)
        Text(
            "Launcher Android untuk instalasi Naruto Shippuden: Ultimate Ninja Storm Revolution milik pengguna.",
            style = MaterialTheme.typography.bodyMedium
        )
        Button(onClick = onChooseFolder, modifier = Modifier.fillMaxWidth()) {
            Text("Pilih folder game")
        }
        Card(modifier = Modifier.fillMaxWidth()) {
            Column(modifier = Modifier.padding(16.dp)) {
                Text("Status pemeriksaan", style = MaterialTheme.typography.titleMedium)
                Spacer(modifier = Modifier.height(8.dp))
                Text(status)
                folderUri?.let {
                    Spacer(modifier = Modifier.height(8.dp))
                    Text("Folder URI tersimpan", style = MaterialTheme.typography.labelMedium)
                    Text(it.toString(), style = MaterialTheme.typography.bodySmall)
                }
            }
        }
        Text("File EXE tingkat teratas", style = MaterialTheme.typography.titleMedium)
        if (executables.isEmpty()) {
            Text("Belum ada kandidat EXE untuk ditampilkan.")
        } else {
            LazyColumn(
                modifier = Modifier.weight(1f),
                verticalArrangement = Arrangement.spacedBy(6.dp)
            ) {
                items(executables) { name ->
                    Card(modifier = Modifier.fillMaxWidth()) {
                        Text(name, modifier = Modifier.padding(12.dp))
                    }
                }
            }
        }
        Text(
            "Integrasi peluncuran Winlator belum diaktifkan. API backend harus diverifikasi terlebih dahulu.",
            style = MaterialTheme.typography.bodySmall
        )
    }
}
