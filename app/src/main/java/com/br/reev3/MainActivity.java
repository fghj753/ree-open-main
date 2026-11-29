package com.br.reev3;

import android.Manifest;
import android.content.Intent;
import android.content.pm.PackageManager;
import android.net.Uri;
import android.os.Build;
import android.os.Bundle;
import android.provider.Settings;
import android.util.Log;
import android.widget.Toast;

import androidx.annotation.NonNull;
import androidx.appcompat.app.AppCompatActivity;
import androidx.core.app.ActivityCompat;
import androidx.core.content.ContextCompat;

public class MainActivity extends AppCompatActivity {
    private static final String TAG = "MansoryMain";
    private static final int OVERLAY_PERMISSION_REQUEST = 1001;

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        setContentView(R.layout.activity_main);

        findViewById(R.id.btn_start).setOnClickListener(v -> {
            if (checkOverlayPermission()) {
                startServices();
            } else {
                requestOverlayPermission();
            }
        });

        findViewById(R.id.btn_stop).setOnClickListener(v -> stopServices());

        findViewById(R.id.btn_preview).setOnClickListener(v -> {
            startActivity(new Intent(this, MenuPreviewActivity.class));
        });
    }

    private boolean checkOverlayPermission() {
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.M) {
            return Settings.canDrawOverlays(this);
        }
        return true;
    }

    private void requestOverlayPermission() {
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.M) {
            Intent intent = new Intent(Settings.ACTION_MANAGE_OVERLAY_PERMISSION,
                    Uri.parse("package:" + getPackageName()));
            startActivityForResult(intent, OVERLAY_PERMISSION_REQUEST);
        }
    }

    @Override
    protected void onActivityResult(int requestCode, int resultCode, Intent data) {
        super.onActivityResult(requestCode, resultCode, data);
        if (requestCode == OVERLAY_PERMISSION_REQUEST) {
            if (checkOverlayPermission()) {
                startServices();
            } else {
                Toast.makeText(this, "Overlay permission required", Toast.LENGTH_SHORT).show();
            }
        }
    }

    private void startServices() {
        Intent injectorIntent = new Intent(this, InjectorService.class);
        ContextCompat.startForegroundService(this, injectorIntent);

        Intent overlayIntent = new Intent(this, OverlayService.class);
        ContextCompat.startForegroundService(this, overlayIntent);

        Toast.makeText(this, "Services started - injection in progress", Toast.LENGTH_SHORT).show();
        Log.i(TAG, "Services started");
    }

    private void stopServices() {
        stopService(new Intent(this, InjectorService.class));
        stopService(new Intent(this, OverlayService.class));
        Toast.makeText(this, "Services stopped", Toast.LENGTH_SHORT).show();
        Log.i(TAG, "Services stopped");
    }
}