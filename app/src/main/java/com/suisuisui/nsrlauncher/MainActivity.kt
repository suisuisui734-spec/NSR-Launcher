package com.suisuisui.nsrlauncher

import android.content.Intent
import android.net.Uri
import android.os.Bundle
import androidx.activity.ComponentActivity
import androidx.activity.compose.setContent
import androidx.activity.result.contract.ActivityResultContracts
import androidx.compose.foundation.clickable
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
import androidx.lifecycle.lifecycleScope
import kotlinx.coroutines.CancellationException
import kotlinx.coroutines.Job
import kotlinx.coroutines.launch

class MainActivity : ComponentActivity() {
    private val preferences by lazy {
        getSharedPreferences(PREFERENCES_NAME, MODE_PRIVATE)
    }
    private val folderRepository by lazy { GameFolderRepository(applicationContext) }

    private var selectedFolder by mutableStateOf<Uri?>(null)
    private var executableCandidates by mutableStateOf<List<GameExecutable>>(emptyList())
    private var selectedExecutable by mutableStateOf<GameExecutable?>(null)
    private var statusMessage by mutableStateOf("Native backend: ${NativeBackend.version()} — pilih folder instalasi game.")
    private var scanJob: Job? = null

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
                Intent.FLAG_GRANT_READ_URI_PERMISSION
            )
            true
        } catch (_: SecurityException) {
            false
        } catch (_: IllegalArgumentException) {
            false
        }

        if (!persisted) {
            clearSelection()
            statusMessage = "Izin baca folder tidak dapat disimpan. Silakan pilih folder lain."
            return@registerForActivityResult
        }

        selectedFolder = uri
        selectedExecutable = null
        executableCandidates = emptyList()
        preferences.edit()
            .putString(KEY_FOLDER_URI, uri.toString())
            .remove(KEY_EXECUTABLE_URI)
            .apply()
        inspectFolder(uri)
    }

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        restoreSavedSelection()

        setContent {
            MaterialTheme {
                Surface(modifier = Modifier.fillMaxSize()) {
                    LauncherScreen(
                        status = statusMessage,
                        folderUri = selectedFolder,
                        executables = executableCandidates,
                        selectedExecutableUri = selectedExecutable?.uri,
                        onChooseFolder = { folderPicker.launch(null) },
                        onSelectExecutable = ::selectExecutable
                    )
                }
            }
        }

        selectedFolder?.let(::inspectFolder)
    }

    override fun onDestroy() {
        scanJob?.cancel()
        super.onDestroy()
    }

    private fun restoreSavedSelection() {
        val savedFolder = preferences.getString(KEY_FOLDER_URI, null)?.let(Uri::parse)
            ?: return
        val hasReadGrant = contentResolver.persistedUriPermissions.any {
            it.uri == savedFolder && it.isReadPermission
        }

        if (!hasReadGrant) {
            clearSelection()
            statusMessage = "Izin folder sebelumnya sudah tidak tersedia. Pilih ulang folder game."
            return
        }

        selectedFolder = savedFolder
        val savedExecutable = preferences.getString(KEY_EXECUTABLE_URI, null)
        if (savedExecutable != null) {
            selectedExecutable = GameExecutable(
                name = savedExecutable.substringAfterLast('/').ifBlank { "EXE terpilih" },
                uri = Uri.parse(savedExecutable),
                relativePath = savedExecutable
            )
        }
        statusMessage = "Memulihkan folder game tersimpan..."
    }

    private fun inspectFolder(uri: Uri) {
        scanJob?.cancel()
        statusMessage = "Memindai folder game..."
        scanJob = lifecycleScope.launch {
            try {
                val result = folderRepository.scan(uri)
                executableCandidates = result.executables
                val selectedUri = selectedExecutable?.uri
                selectedExecutable = result.executables.firstOrNull { it.uri == selectedUri }

                if (selectedExecutable == null) {
                    preferences.edit().remove(KEY_EXECUTABLE_URI).apply()
                }

                val scanSummary = "Memeriksa ${result.entriesInspected} item di ${result.directoriesVisited} folder."
                statusMessage = when {
                    result.executables.isEmpty() ->
                        "Tidak ditemukan file EXE. $scanSummary"
                    result.truncated ->
                        "Ditemukan ${result.executables.size} kandidat EXE. Pemindaian dibatasi demi keamanan. $scanSummary"
                    else ->
                        "Ditemukan ${result.executables.size} kandidat EXE. $scanSummary"
                }
            } catch (error: CancellationException) {
                throw error
            } catch (error: SecurityException) {
                executableCandidates = emptyList()
                selectedExecutable = null
                statusMessage = error.message ?: "Izin baca folder tidak tersedia."
            } catch (error: IllegalStateException) {
                executableCandidates = emptyList()
                selectedExecutable = null
                statusMessage = error.message ?: "Folder game tidak dapat dibaca."
            } catch (_: Exception) {
                executableCandidates = emptyList()
                selectedExecutable = null
                statusMessage = "Terjadi kesalahan saat memindai folder game."
            }
        }
    }

    private fun selectExecutable(executable: GameExecutable) {
        selectedExecutable = executable
        preferences.edit()
            .putString(KEY_EXECUTABLE_URI, executable.uri.toString())
            .apply()
        statusMessage = "EXE dipilih: ${executable.relativePath}. Integrasi peluncuran belum diaktifkan."
    }

    private fun clearSelection() {
        scanJob?.cancel()
        selectedFolder = null
        selectedExecutable = null
        executableCandidates = emptyList()
        preferences.edit()
            .remove(KEY_FOLDER_URI)
            .remove(KEY_EXECUTABLE_URI)
            .apply()
    }

    private companion object {
        const val PREFERENCES_NAME = "nsr_launcher_preferences"
        const val KEY_FOLDER_URI = "game_folder_uri"
        const val KEY_EXECUTABLE_URI = "game_executable_uri"
    }
}

@Composable
private fun LauncherScreen(
    status: String,
    folderUri: Uri?,
    executables: List<GameExecutable>,
    selectedExecutableUri: Uri?,
    onChooseFolder: () -> Unit,
    onSelectExecutable: (GameExecutable) -> Unit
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
                    Text("Folder game tersimpan", style = MaterialTheme.typography.labelMedium)
                    Text(it.toString(), style = MaterialTheme.typography.bodySmall)
                }
                selectedExecutableUri?.let {
                    Spacer(modifier = Modifier.height(8.dp))
                    Text("EXE terpilih", style = MaterialTheme.typography.labelMedium)
                    Text(it.toString(), style = MaterialTheme.typography.bodySmall)
                }
            }
        }
        Text("Kandidat executable", style = MaterialTheme.typography.titleMedium)
        if (executables.isEmpty()) {
            Text("Belum ada kandidat EXE untuk ditampilkan.")
        } else {
            LazyColumn(
                modifier = Modifier.weight(1f),
                verticalArrangement = Arrangement.spacedBy(6.dp)
            ) {
                items(executables, key = { it.uri.toString() }) { executable ->
                    val isSelected = executable.uri == selectedExecutableUri
                    Card(
                        modifier = Modifier
                            .fillMaxWidth()
                            .clickable { onSelectExecutable(executable) }
                    ) {
                        Column(modifier = Modifier.padding(12.dp)) {
                            Text(
                                executable.name,
                                style = MaterialTheme.typography.titleSmall,
                                color = if (isSelected) MaterialTheme.colorScheme.primary
                                else MaterialTheme.colorScheme.onSurface
                            )
                            Text(
                                executable.relativePath,
                                style = MaterialTheme.typography.bodySmall
                            )
                            if (isSelected) {
                                Text("EXE utama terpilih", style = MaterialTheme.typography.labelSmall)
                            }
                        }
                    }
                }
            }
        }
        Text(
            "Peluncuran Winlator belum diaktifkan. URI SAF belum dapat dianggap sebagai path file Linux/Winlator.",
            style = MaterialTheme.typography.bodySmall
        )
    }
}
