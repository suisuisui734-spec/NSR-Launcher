package com.winlator;

import android.app.Activity;
import android.content.Intent;
import android.content.SharedPreferences;
import android.net.Uri;
import android.os.Bundle;
import android.provider.DocumentsContract;
import android.view.Gravity;
import android.view.View;
import android.view.ViewGroup;
import android.widget.Button;
import android.widget.LinearLayout;
import android.widget.ScrollView;
import android.widget.TextView;

import androidx.annotation.NonNull;
import androidx.annotation.Nullable;
import androidx.fragment.app.Fragment;

import java.util.List;

public final class NSRLauncherFragment extends Fragment {
    private static final int REQUEST_GAME_FOLDER = 731;
    private static final String PREFS_NAME = "nsr_launcher";
    private static final String KEY_GAME_TREE_URI = "game_tree_uri";

    private TextView folderStatus;

    @Nullable
    @Override
    public View onCreateView(@NonNull android.view.LayoutInflater inflater,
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
        description.setText("Launcher khusus untuk game PC milikmu. Pilih folder instalasi, lalu siapkan container Winlator yang akan menjalankan game.");
        description.setTextSize(14);
        description.setPadding(0, dp(12), 0, dp(20));
        content.addView(description, matchWrap());

        folderStatus = new TextView(requireContext());
        folderStatus.setTextSize(14);
        folderStatus.setPadding(0, 0, 0, dp(16));
        content.addView(folderStatus, matchWrap());
        updateFolderStatus();

        Button chooseFolder = new Button(requireContext());
        chooseFolder.setText("Pilih folder game");
        chooseFolder.setOnClickListener(view -> openFolderPicker());
        content.addView(chooseFolder, matchWrap());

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
        notice.setText("Status integrasi: pemilihan folder sudah tersedia dan URI disimpan dengan izin akses persisten. Penghubung folder Android ke drive/container Wine serta peluncuran otomatis NSR masih dalam tahap implementasi; pemilihan folder belum berarti game siap dijalankan.");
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
                || data == null || data.getData() == null) {
            return;
        }

        Uri treeUri = data.getData();
        int grantedFlags = data.getFlags()
                & (Intent.FLAG_GRANT_READ_URI_PERMISSION | Intent.FLAG_GRANT_WRITE_URI_PERMISSION);
        try {
            requireContext().getContentResolver()
                    .takePersistableUriPermission(treeUri, grantedFlags);
            requireContext().getSharedPreferences(PREFS_NAME, 0).edit()
                    .putString(KEY_GAME_TREE_URI, treeUri.toString())
                    .apply();
            updateFolderStatus();
        }
        catch (SecurityException exception) {
            if (folderStatus != null) {
                folderStatus.setText("Izin folder tidak dapat disimpan. Silakan pilih folder lagi.");
            }
        }
    }

    private void updateFolderStatus() {
        if (folderStatus == null) return;
        SharedPreferences preferences = requireContext().getSharedPreferences(PREFS_NAME, 0);
        String savedUri = preferences.getString(KEY_GAME_TREE_URI, null);
        if (savedUri == null) {
            folderStatus.setText("Folder game: belum dipilih");
            return;
        }

        Uri uri = Uri.parse(savedUri);
        List<android.content.UriPermission> permissions = requireContext()
                .getContentResolver().getPersistedUriPermissions();
        boolean hasPermission = false;
        for (android.content.UriPermission permission : permissions) {
            if (uri.equals(permission.getUri()) && permission.isReadPermission()) {
                hasPermission = true;
                break;
            }
        }

        if (!hasPermission) {
            folderStatus.setText("Folder game tersimpan, tetapi izinnya tidak aktif. Pilih ulang folder game.");
            return;
        }

        String displayName = uri.toString();
        try {
            if (DocumentsContract.isTreeUri(uri)) {
                String documentId = DocumentsContract.getTreeDocumentId(uri);
                int separator = documentId.lastIndexOf(':');
                displayName = separator >= 0 ? documentId.substring(separator + 1) : documentId;
                if (displayName.isEmpty()) displayName = "Penyimpanan";
            }
        }
        catch (IllegalArgumentException ignored) {
            // Keep the persisted URI as a safe fallback label.
        }
        folderStatus.setText("Folder game dipilih: " + displayName);
    }

    private int dp(int value) {
        return Math.round(value * getResources().getDisplayMetrics().density);
    }

    private LinearLayout.LayoutParams matchWrap() {
        return new LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT,
                ViewGroup.LayoutParams.WRAP_CONTENT);
    }
}
