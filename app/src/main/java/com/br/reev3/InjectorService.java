package com.br.reev3;

import android.app.Notification;
import android.app.NotificationChannel;
import android.app.NotificationManager;
import android.app.Service;
import android.content.Intent;
import android.os.Build;
import android.os.IBinder;
import android.util.Log;

import androidx.core.app.NotificationCompat;

public class InjectorService extends Service {
    private static final String TAG = "MansoryInjector";
    private static final String TARGET_PACKAGE = "com.br.top";
    private static final String LIB_NAME = "libholisory.so";
    private static final String CHANNEL_ID = "injector_channel";
    private static final int NOTIFICATION_ID = 1;

    static {
        System.loadLibrary("injector");
        System.loadLibrary("holisory");
    }

    private native boolean injectLibrary(String libPath, String packageName);
    private native int findTargetPid(String packageName);

    @Override
    public void onCreate() {
        super.onCreate();
        createNotificationChannel();
        Notification notification = new NotificationCompat.Builder(this, CHANNEL_ID)
                .setContentTitle("Mansory Injector")
                .setContentText("Injecting into com.br.top...")
                .setSmallIcon(R.mipmap.ic_launcher)
                .setPriority(NotificationCompat.PRIORITY_LOW)
                .setOngoing(true)
                .build();
        startForeground(NOTIFICATION_ID, notification);
    }

    private void createNotificationChannel() {
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.O) {
            NotificationChannel channel = new NotificationChannel(
                    CHANNEL_ID, "Injector Service", NotificationManager.IMPORTANCE_LOW);
            channel.setDescription("Background injection service");
            NotificationManager manager = getSystemService(NotificationManager.class);
            manager.createNotificationChannel(channel);
        }
    }

    @Override
    public IBinder onBind(Intent intent) {
        return null;
    }

    @Override
    public int onStartCommand(Intent intent, int flags, int startId) {
        new Thread(() -> {
            try {
                Thread.sleep(2000);
            } catch (InterruptedException e) {
                e.printStackTrace();
            }

            String libPath = getApplicationInfo().nativeLibraryDir + "/" + LIB_NAME;
            Log.i(TAG, "Library path: " + libPath);

            int pid = findTargetPid(TARGET_PACKAGE);
            if (pid > 0) {
                Log.i(TAG, "Target found, PID: " + pid);
                boolean success = injectLibrary(libPath, TARGET_PACKAGE);
                Log.i(TAG, "Injection " + (success ? "succeeded" : "failed"));
            } else {
                Log.e(TAG, "Target process not found: " + TARGET_PACKAGE);
            }
            stopSelf();
        }).start();

        return START_STICKY;
    }
}