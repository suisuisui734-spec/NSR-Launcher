package com.winlator;

import android.app.Activity;
import android.content.Intent;
import android.content.SharedPreferences;
import android.net.Uri;
import android.os.Bundle;
import android.os.Environment;
import android.provider.DocumentsContract;
import android.view.Gravity;
import android.view.ViewGroup;
import android.widget.Button;
import android.widget.LinearLayout;
import android.widget.ScrollView;
import android.widget.TextView;

import androidx.annotation.NonNull;
import androidx.annotation.Nullable;
import androidx.appcompat.app.AlertDialog;
import androidx.fragment.app.Fragment;

import com.winlator.container.Container;
import com.winlator.container.ContainerManager;
import com.winlator.container.Drive;
import com.winlator.xenvironment.RootFS;

import java.io.File;
import java.io.IOException;
import java.util.ArrayList;
import java.util.HashSet;
import java.util.Locale;
import java.util.Set;

public final class NSRLauncherFragment extends Fragment {
    private static final int REQUEST_GAME_FOLDER = 731;
    private static final String PREFS_NAME = "nsr_launcher";
    private static final String KEY_GAME_TREE_URI = "game_tree_uri";
    private static final String KEY_CONTAINER_ID = "container_id";
    private static final String KEY_DRIVE_LETTER = "drive_letter";
    private TextView folderStatus;
    private TextView connectionStatus;
    private Button browseButton;
    private Button launchButton;
    private TextView executableStatus;
    private TextView diagnosticsStatus;
    private File detectedExecutable;
    private boolean initialResumeHandled;
    private boolean launchInProgress;

    @Override
    public void onResume() {
        super.onResume();
        if (initialResumeHandled || launchInProgress) return;
        initialResumeHandled = true;
        if (!hasSavedLaunchConfiguration()) return;
        launchGame();
    }

    private boolean hasSavedLaunchConfiguration() {
        Uri treeUri = getSavedTreeUri();
        int containerId = preferences().getInt(KEY_CONTAINER_ID, -1);
        String driveLetter = preferences().getString(KEY_DRIVE_LETTER, null);
        if (treeUri == null || containerId < 0 || driveLetter == null || driveLetter.isEmpty()) return false;
        for (android.content.UriPermission permission : requireContext().getContentResolver().getPersistedUriPermissions()) {
            if (treeUri.equals(permission.getUri()) && permission.isReadPermission()) return true;
        }
        return false;
    }

    @Nullable
    @Override
    public android.view.View onCreateView(@NonNull android.view.LayoutInflater inflater,
                                          @Nullable ViewGroup container,
                                          @Nullable Bundle savedInstanceState) {
        int horizontalPadding = dp(20);
        LinearLayout content = new LinearLayout(requireContext());
        content.setOrientation(LinearLayout.VERTICAL);
        content.setPadding(horizontalPadding, dp(24), horizontalPadding, dp(24));

        TextView heading = new TextView(requireContext());
        heading.setText("Naruto Shippuden: Ultimate Ninja Storm Revolution");
        heading.setTextSize(22);
        heading.setGravity(Gravity.CENTER_VERTICAL);
        content.addView(heading, matchWrap());

        TextView description = new TextView(requireContext());
        description.setText("Launcher khusus untuk game PC milikmu. Pilih folder instalasi, hubungkan ke container, lalu jalankan NSUNSR.exe melalui sistem Winlator.");
        description.setTextSize(14);
        description.setPadding(0, dp(12), 0, dp(20));
        content.addView(description, matchWrap());

        folderStatus = new TextView(requireContext());
        folderStatus.setTextSize(14);
        folderStatus.setPadding(0, 0, 0, dp(12));
        content.addView(folderStatus, matchWrap());
        updateFolderStatus();

        Button chooseFolder = new Button(requireContext());
        chooseFolder.setText("Pilih folder game");
        chooseFolder.setOnClickListener(view -> openFolderPicker());
        content.addView(chooseFolder, matchWrap());

        Button connectFolder = new Button(requireContext());
        connectFolder.setText("Hubungkan folder ke container");
        connectFolder.setOnClickListener(view -> chooseContainerForFolder());
        content.addView(connectFolder, matchWrap());

        connectionStatus = new TextView(requireContext());
        connectionStatus.setTextSize(14);
        connectionStatus.setPadding(0, dp(12), 0, dp(8));
        content.addView(connectionStatus, matchWrap());

        browseButton = new Button(requireContext());
        browseButton.setText("Buka folder game di container");
        browseButton.setOnClickListener(view -> openGameFolderInContainer());
        content.addView(browseButton, matchWrap());

        executableStatus = new TextView(requireContext());
        executableStatus.setTextSize(14);
        executableStatus.setPadding(0, dp(12), 0, dp(8));
        content.addView(executableStatus, matchWrap());

        launchButton = new Button(requireContext());
        launchButton.setText("Jalankan Naruto Storm Revolution");
        launchButton.setOnClickListener(view -> launchGame());
        content.addView(launchButton, matchWrap());

        TextView diagnosticsHeading = new TextView(requireContext());
        diagnosticsHeading.setText("Diagnostik kesiapan");
        diagnosticsHeading.setTextSize(18);
        diagnosticsHeading.setPadding(0, dp(24), 0, dp(8));
        content.addView(diagnosticsHeading, matchWrap());

        diagnosticsStatus = new TextView(requireContext());
        diagnosticsStatus.setTextSize(13);
        diagnosticsStatus.setPadding(0, 0, 0, dp(8));
        content.addView(diagnosticsStatus, matchWrap());

        Button refreshDiagnostics = new Button(requireContext());
        refreshDiagnostics.setText("Periksa ulang kesiapan");
        refreshDiagnostics.setOnClickListener(view -> {
            updateFolderStatus();
            updateConnectionStatus();
        });
        content.addView(refreshDiagnostics, matchWrap());
        updateConnectionStatus();

        Button containers = new Button(requireContext());
        containers.setText("Kelola container");
        containers.setOnClickListener(view -> ((MainActivity) requireActivity())
                .showFragment(new ContainersFragment()));
        content.addView(containers, matchWrap());

        Button shortcuts = new Button(requireContext());
        shortcuts.setText("Buka daftar program Winlator");
        shortcuts.setOnClickListener(view -> ((MainActivity) requireActivity())
                .showFragment(new ShortcutsFragment()));
        content.addView(shortcuts, matchWrap());

        TextView notice = new TextView(requireContext());
        notice.setText("Folder dipetakan sebagai drive tambahan tanpa menyalin file game. Pemetaan langsung saat ini hanya mendukung penyimpanan internal bersama Android (primary volume). Kartu SD dan penyedia dokumen lain belum didukung. Tombol jalankan meneruskan NSUNSR.exe ke alur internal Winlator. Keberhasilan game boot masih perlu diuji pada perangkat Android nyata.");
        notice.setTextSize(12);
        notice.setPadding(0, dp(20), 0, 0);
        content.addView(notice, matchWrap());

        ScrollView scrollView = new ScrollView(requireContext());
        scrollView.addView(content);
        return scrollView;
    }

    private void openFolderPicker() {
        Intent intent = new Intent(Intent.ACTION_OPEN_DOCUMENT_TREE);
        intent.addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION
                | Intent.FLAG_GRANT_WRITE_URI_PERMISSION
                | Intent.FLAG_GRANT_PERSISTABLE_URI_PERMISSION);
        startActivityForResult(intent, REQUEST_GAME_FOLDER);
    }

    @Override
    public void onActivityResult(int requestCode, int resultCode, @Nullable Intent data) {
        super.onActivityResult(requestCode, resultCode, data);
        if (requestCode != REQUEST_GAME_FOLDER || resultCode != Activity.RESULT_OK
                || data == null || data.getData() == null) return;

        Uri treeUri = data.getData();
        int grantedFlags = data.getFlags()
                & (Intent.FLAG_GRANT_READ_URI_PERMISSION | Intent.FLAG_GRANT_WRITE_URI_PERMISSION);
        try {
            requireContext().getContentResolver().takePersistableUriPermission(treeUri, grantedFlags);
            preferences().edit().putString(KEY_GAME_TREE_URI, treeUri.toString())
                    .remove(KEY_CONTAINER_ID).remove(KEY_DRIVE_LETTER).apply();
            updateFolderStatus();
            updateConnectionStatus();
        }
        catch (SecurityException exception) {
            if (folderStatus != null) folderStatus.setText("Izin folder tidak dapat disimpan. Silakan pilih folder lagi.");
        }
    }

    private void chooseContainerForFolder() {
        Uri treeUri = getSavedTreeUri();
        if (treeUri == null) {
            showMessage("Pilih folder game terlebih dahulu.");
            return;
        }

        final File gameDirectory;
        try {
            gameDirectory = resolvePrimaryStorageTree(treeUri);
        }
        catch (IOException | IllegalArgumentException exception) {
            showMessage(exception.getMessage() != null ? exception.getMessage()
                    : "Folder tidak dapat dipetakan ke filesystem Android.");
            return;
        }

        if (!RootFS.find(requireContext()).isValid()) {
            showMessage("Winlator belum selesai menyiapkan system files. Tunggu proses instalasi selesai, lalu coba lagi.");
            return;
        }

        ArrayList<Container> containers = new ContainerManager(requireContext()).getContainers();
        if (containers.isEmpty()) {
            showMessage("Belum ada container. Buat container Winlator terlebih dahulu, lalu hubungkan folder game.");
            return;
        }

        String[] names = new String[containers.size()];
        for (int i = 0; i < containers.size(); i++) names[i] = containers.get(i).getName();
        new AlertDialog.Builder(requireContext()).setTitle("Pilih container")
                .setItems(names, (dialog, which) -> connectFolderToContainer(containers.get(which), gameDirectory))
                .setNegativeButton("Batal", null).show();
    }

    private void connectFolderToContainer(Container container, File gameDirectory) {
        try {
            String targetPath = gameDirectory.getCanonicalPath();
            Set<String> usedLetters = new HashSet<>();
            String existingLetter = null;
            int driveCount = 0;

            for (Drive drive : container.drivesIterator()) {
                driveCount++;
                usedLetters.add(drive.letter.toUpperCase(Locale.ROOT));
                if (new File(drive.path).getCanonicalPath().equals(targetPath)) {
                    existingLetter = drive.letter.toUpperCase(Locale.ROOT);
                }
            }

            String driveLetter = existingLetter;
            if (driveLetter == null) {
                if (driveCount >= Container.MAX_DRIVE_LETTERS) {
                    showMessage("Container sudah mencapai batas jumlah drive. Hapus drive yang tidak digunakan melalui pengaturan container.");
                    return;
                }
                for (char candidate = 'F'; candidate <= 'Z'; candidate++) {
                    String letter = String.valueOf(candidate);
                    if (!usedLetters.contains(letter)) {
                        driveLetter = letter;
                        break;
                    }
                }
                if (driveLetter == null) {
                    showMessage("Tidak ada huruf drive yang tersedia.");
                    return;
                }
                container.setDrives(container.getDrives() + driveLetter + ":" + targetPath);
                container.saveData();
            }

            preferences().edit().putInt(KEY_CONTAINER_ID, container.id)
                    .putString(KEY_DRIVE_LETTER, driveLetter).apply();
            updateConnectionStatus();
            showMessage("Folder game terhubung sebagai drive " + driveLetter + ": pada container " + container.getName() + ". File tidak disalin. Buka folder game untuk memeriksa isinya.");
        }
        catch (IOException exception) {
            showMessage("Tidak dapat memvalidasi lokasi folder game.");
        }
    }

    private File resolvePrimaryStorageTree(Uri treeUri) throws IOException {
        if (!DocumentsContract.isTreeUri(treeUri)
                || !"com.android.externalstorage.documents".equals(treeUri.getAuthority())) {
            throw new IllegalArgumentException("Penyedia folder ini belum didukung. Pilih folder dari penyimpanan internal bersama Android.");
        }

        String documentId = DocumentsContract.getTreeDocumentId(treeUri);
        int separator = documentId.indexOf(':');
        if (separator <= 0 || !"primary".equalsIgnoreCase(documentId.substring(0, separator))) {
            throw new IllegalArgumentException("Pemetaan langsung saat ini hanya mendukung penyimpanan internal bersama (primary), bukan kartu SD.");
        }

        String relativePath = documentId.substring(separator + 1);
        File storageRoot = Environment.getExternalStorageDirectory().getCanonicalFile();
        File selected = new File(storageRoot, relativePath).getCanonicalFile();
        String rootPath = storageRoot.getPath();
        String selectedPath = selected.getPath();
        if (!selectedPath.equals(rootPath) && !selectedPath.startsWith(rootPath + File.separator)) {
            throw new IllegalArgumentException("Lokasi folder berada di luar penyimpanan internal yang didukung.");
        }
        if (!selected.isDirectory() || !selected.canRead()) {
            throw new IllegalArgumentException("Folder tidak tersedia atau tidak dapat dibaca oleh aplikasi. Periksa izin penyimpanan Android.");
        }
        return selected;
    }

    private void openGameFolderInContainer() {
        int containerId = preferences().getInt(KEY_CONTAINER_ID, -1);
        String driveLetter = preferences().getString(KEY_DRIVE_LETTER, null);
        Uri treeUri = getSavedTreeUri();
        if (containerId < 0 || driveLetter == null || treeUri == null) {
            showMessage("Hubungkan folder game ke container terlebih dahulu.");
            return;
        }

        try {
            File folder = resolvePrimaryStorageTree(treeUri);
            ContainerManager manager = new ContainerManager(requireContext());
            Container container = manager.getContainerById(containerId);
            if (container == null) {
                preferences().edit().remove(KEY_CONTAINER_ID).remove(KEY_DRIVE_LETTER).apply();
                updateConnectionStatus();
                showMessage("Container yang dipilih sudah tidak ada. Hubungkan kembali folder ke container yang tersedia.");
                return;
            }

            String expectedPath = folder.getCanonicalPath();
            boolean driveExists = false;
            for (Drive drive : container.drivesIterator()) {
                if (drive.letter.equalsIgnoreCase(driveLetter)
                        && new File(drive.path).getCanonicalPath().equals(expectedPath)) {
                    driveExists = true;
                    break;
                }
            }
            if (!driveExists) {
                preferences().edit().remove(KEY_CONTAINER_ID).remove(KEY_DRIVE_LETTER).apply();
                updateConnectionStatus();
                showMessage("Pemetaan drive tidak ditemukan pada container. Hubungkan kembali folder game.");
                return;
            }

            ((MainActivity) requireActivity()).showFragment(
                    new ContainerFileManagerFragment(containerId, expectedPath));
        }
        catch (IOException | IllegalArgumentException exception) {
            showMessage(exception.getMessage() != null ? exception.getMessage() : "Folder game tidak dapat dibuka.");
        }
    }

    private Uri getSavedTreeUri() {
        String value = preferences().getString(KEY_GAME_TREE_URI, null);
        return value == null ? null : Uri.parse(value);
    }

    private void updateFolderStatus() {
        if (folderStatus == null) return;
        Uri uri = getSavedTreeUri();
        if (uri == null) {
            folderStatus.setText("Folder game: belum dipilih");
            return;
        }

        boolean hasReadPermission = false;
        for (android.content.UriPermission permission : requireContext()
                .getContentResolver().getPersistedUriPermissions()) {
            if (uri.equals(permission.getUri()) && permission.isReadPermission()) {
                hasReadPermission = true;
                break;
            }
        }
        if (!hasReadPermission) {
            folderStatus.setText("Folder game tersimpan, tetapi izinnya tidak aktif. Pilih ulang folder game.");
            return;
        }

        String displayName = "Folder dipilih";
        try {
            String documentId = DocumentsContract.getTreeDocumentId(uri);
            int separator = documentId.lastIndexOf(':');
            displayName = separator >= 0 ? documentId.substring(separator + 1) : documentId;
            if (displayName.isEmpty()) displayName = "Penyimpanan internal";
        }
        catch (IllegalArgumentException ignored) {
            // Keep the generic folder label for non-standard providers.
        }
        folderStatus.setText("Folder game: " + displayName);
    }

    private void updateConnectionStatus() {
        if (connectionStatus == null || browseButton == null) return;
        int containerId = preferences().getInt(KEY_CONTAINER_ID, -1);
        String driveLetter = preferences().getString(KEY_DRIVE_LETTER, null);
        boolean connected = containerId >= 0 && driveLetter != null;
        connectionStatus.setText(connected
                ? "Drive game: " + driveLetter + ": — Container #" + containerId
                : "Drive game: belum dihubungkan ke container");
        browseButton.setEnabled(connected);
        refreshGameExecutable();
        refreshDiagnostics();
    }

    private void refreshDiagnostics() {
        if (diagnosticsStatus == null) return;

        StringBuilder report = new StringBuilder();
        boolean rootFsReady = false;
        try {
            rootFsReady = RootFS.find(requireContext()).isValid();
        }
        catch (RuntimeException exception) {
            report.append("System files: pemeriksaan gagal (")
                    .append(exception.getClass().getSimpleName()).append(")\n");
        }
        if (report.length() == 0) {
            report.append("System files: ").append(rootFsReady ? "siap" : "belum siap").append('\n');
        }

        int containerId = preferences().getInt(KEY_CONTAINER_ID, -1);
        String driveLetter = preferences().getString(KEY_DRIVE_LETTER, null);
        boolean containerReady = false;
        boolean driveReady = false;
        if (containerId >= 0) {
            try {
                Container container = new ContainerManager(requireContext()).getContainerById(containerId);
                containerReady = container != null;
                report.append("Container: ").append(containerReady
                        ? container.getName() + " (#" + containerId + ")" : "tidak ditemukan").append('\n');

                Uri treeUri = getSavedTreeUri();
                if (containerReady && treeUri != null && driveLetter != null) {
                    String expectedPath = resolvePrimaryStorageTree(treeUri).getCanonicalPath();
                    for (Drive drive : container.drivesIterator()) {
                        if (drive.letter.equalsIgnoreCase(driveLetter)
                                && new File(drive.path).getCanonicalPath().equals(expectedPath)) {
                            driveReady = true;
                            break;
                        }
                    }
                }
            }
            catch (IOException | RuntimeException exception) {
                report.append("Pemetaan drive: pemeriksaan gagal (")
                        .append(exception.getClass().getSimpleName()).append(")\n");
            }
        }
        else {
            report.append("Container: belum dipilih\n");
        }

        if (containerId >= 0 && driveLetter != null) {
            report.append("Drive game: ").append(driveReady
                    ? driveLetter + ": terhubung" : driveLetter + ": tidak valid").append('\n');
        }
        else {
            report.append("Drive game: belum dikonfigurasi\n");
        }

        boolean executableReady = detectedExecutable != null
                && detectedExecutable.isFile() && detectedExecutable.canRead()
                && detectedExecutable.length() > 0;
        report.append("NSUNSR.exe: ").append(executableReady ? "ditemukan" : "belum valid").append('\n');
        report.append("Profil kontrol: ID 9001 (Xbox-style touch) — ")
                .append("akan diminta saat sesi NSR dimulai").append('\n');

        boolean ready = rootFsReady && containerReady && driveReady && executableReady;
        report.append("Status konfigurasi: ").append(ready
                ? "lolos pemeriksaan awal" : "perlu tindakan sebelum menjalankan");
        report.append("\nCatatan: pemeriksaan ini tidak menguji boot game atau input controller.");
        diagnosticsStatus.setText(report.toString());
        if (launchButton != null) launchButton.setEnabled(ready);
    }

    private void refreshGameExecutable() {
        detectedExecutable = null;
        if (executableStatus == null || launchButton == null) return;

        Uri treeUri = getSavedTreeUri();
        if (treeUri == null) {
            executableStatus.setText("Executable: pilih folder game terlebih dahulu.");
            launchButton.setEnabled(false);
            return;
        }

        try {
            File gameDirectory = resolvePrimaryStorageTree(treeUri);
            File[] entries = gameDirectory.listFiles();
            if (entries != null) {
                for (File entry : entries) {
                    if (entry.isFile() && entry.getName().equalsIgnoreCase("NSUNSR.exe")
                            && entry.canRead() && entry.length() > 0) {
                        detectedExecutable = entry;
                        break;
                    }
                }
            }

            if (detectedExecutable != null) {
                executableStatus.setText("Executable ditemukan: " + detectedExecutable.getName());
            }
            else {
                executableStatus.setText("NSUNSR.exe belum ditemukan di folder yang dipilih. Pilih folder instalasi utama game.");
            }
        }
        catch (IOException | IllegalArgumentException exception) {
            executableStatus.setText(exception.getMessage() != null
                    ? exception.getMessage() : "Folder game belum dapat diperiksa.");
        }

        boolean connected = preferences().getInt(KEY_CONTAINER_ID, -1) >= 0
                && preferences().getString(KEY_DRIVE_LETTER, null) != null;
        launchButton.setEnabled(connected && detectedExecutable != null);
    }

    private void launchGame() {
        refreshGameExecutable();
        if (detectedExecutable == null) {
            showMessage("NSUNSR.exe tidak ditemukan atau tidak dapat dibaca di folder game yang dipilih.");
            return;
        }

        int containerId = preferences().getInt(KEY_CONTAINER_ID, -1);
        String driveLetter = preferences().getString(KEY_DRIVE_LETTER, null);
        if (containerId < 0 || driveLetter == null) {
            showMessage("Hubungkan folder game ke container terlebih dahulu.");
            return;
        }

        try {
            if (!RootFS.find(requireContext()).isValid()) {
                showMessage("Winlator belum selesai menyiapkan system files.");
                return;
            }

            ContainerManager manager = new ContainerManager(requireContext());
            Container container = manager.getContainerById(containerId);
            if (container == null) {
                showMessage("Container yang dipilih sudah tidak ada. Hubungkan kembali folder game.");
                updateConnectionStatus();
                return;
            }

            String executablePath = detectedExecutable.getCanonicalPath();
            boolean driveExists = false;
            for (Drive drive : container.drivesIterator()) {
                if (drive.letter.equalsIgnoreCase(driveLetter)
                        && executablePath.startsWith(new File(drive.path).getCanonicalPath() + File.separator)) {
                    driveExists = true;
                    break;
                }
            }
            if (!driveExists) {
                showMessage("Drive game tidak lagi terhubung ke container. Hubungkan kembali folder game.");
                preferences().edit().remove(KEY_CONTAINER_ID).remove(KEY_DRIVE_LETTER).apply();
                updateConnectionStatus();
                return;
            }

            Intent intent = new Intent(requireContext(), XServerDisplayActivity.class);
            intent.putExtra("container_id", containerId);
            intent.putExtra("exec_path", executablePath);
            intent.putExtra("nsr_controls_profile_id", "9001");
            launchInProgress = true;
            try {
                startActivity(intent);
            }
            catch (RuntimeException exception) {
                launchInProgress = false;
                showMessage("Sesi game tidak dapat dimulai: " + exception.getClass().getSimpleName());
            }
        }
        catch (IOException exception) {
            showMessage("Lokasi executable game tidak dapat divalidasi.");
        }
    }

    private SharedPreferences preferences() {
        return requireContext().getSharedPreferences(PREFS_NAME, 0);
    }

    private void showMessage(String message) {
        if (isAdded()) new AlertDialog.Builder(requireContext()).setMessage(message)
                .setPositiveButton("OK", null).show();
    }

    private int dp(int value) {
        return Math.round(value * getResources().getDisplayMetrics().density);
    }

    private LinearLayout.LayoutParams matchWrap() {
        return new LinearLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT,
                ViewGroup.LayoutParams.WRAP_CONTENT);
    }
}
