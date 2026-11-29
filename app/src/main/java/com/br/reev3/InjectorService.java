package com.br.reev3;

import android.app.Service;
import android.content.Intent;
import android.os.IBinder;
import android.util.Log;

public class InjectorService extends Service {
    private static final String TAG = "MansoryInjector";
    private static final String TARGET_PACKAGE = "com.br.top";
    private static final String LIB_NAME = "libholisory.so";

    static {
        System.loadLibrary("injector");
        System.loadLibrary("holisory");
    }

    private native boolean injectLibrary(String libPath, String packageName);
    private native int findTargetPid(String packageName);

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
        }).start();

        return START_STICKY;
    }
}