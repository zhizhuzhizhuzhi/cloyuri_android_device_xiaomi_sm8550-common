package com.xiaomi.settings.touch;

import android.app.Service;
import android.content.BroadcastReceiver;
import android.content.Context;
import android.content.Intent;
import android.content.IntentFilter;
import android.database.ContentObserver;
import android.os.Handler;
import android.os.HandlerThread;
import android.os.IBinder;
import android.os.UserHandle;
import android.provider.Settings;
import android.util.Log;
import java.io.FileWriter;
import java.io.IOException;
import java.nio.file.Files;
import java.nio.file.Paths;

public final class TouchPollingService extends Service {
    static final String KEY = "touch_polling_rate";
    private static final String CONFIG = "/vendor/etc/touch-polling.conf";
    private Handler worker;
    private ContentObserver observer;
    private final BroadcastReceiver screenReceiver = new BroadcastReceiver() {
        @Override public void onReceive(Context context, Intent intent) { worker.post(TouchPollingService.this::apply); }
    };
    private static java.nio.file.Path node() throws IOException {
        String value = Files.readString(Paths.get(CONFIG)).trim();
        if (!value.startsWith("/sys/")) throw new IOException("Invalid touch node");
        return Paths.get(value);
    }
    static synchronized boolean readMode() throws IOException {
        String value = Files.readString(node()).trim();
        if ("1".equals(value)) return true;
        if ("0".equals(value)) return false;
        throw new IOException("Touch mode unavailable");
    }
    private static synchronized void writeMode(boolean checked) throws IOException {
        try (FileWriter writer = new FileWriter(node().toFile())) {
            writer.write(checked ? "1" : "0");
        }
        if (readMode() != checked) throw new IOException("Touch controller did not apply the mode");
    }
    static synchronized boolean changeMode(Context context, boolean checked) throws IOException {
        boolean previous = readMode();
        writeMode(checked);
        if (Settings.System.putIntForUser(context.getContentResolver(), KEY,
                checked ? 1 : 0, UserHandle.USER_CURRENT)) return true;
        writeMode(previous);
        return false;
    }
    private void apply() {
        synchronized (TouchPollingService.class) {
            boolean enabled = Settings.System.getIntForUser(getContentResolver(), KEY, 0,
                    UserHandle.USER_CURRENT) == 1;
            try { writeMode(enabled); }
            catch (IOException | SecurityException e) {
                Log.w("TouchPollingService", "Unable to restore touch mode", e);
            }
        }
    }
    @Override public void onCreate() {
        super.onCreate();
        HandlerThread thread = new HandlerThread("TouchPollingService");
        thread.start();
        worker = new Handler(thread.getLooper());
        observer = new ContentObserver(worker) {
            @Override public void onChange(boolean selfChange) { apply(); }
        };
        getContentResolver().registerContentObserver(Settings.System.getUriFor(KEY), false, observer, UserHandle.USER_ALL);
        IntentFilter filter = new IntentFilter(Intent.ACTION_SCREEN_ON);
        filter.addAction(Intent.ACTION_USER_SWITCHED);
        registerReceiver(screenReceiver, filter);
        worker.post(this::apply);
    }
    @Override public int onStartCommand(Intent intent, int flags, int startId) {
        worker.post(this::apply);
        return START_STICKY;
    }
    @Override public void onDestroy() {
        unregisterReceiver(screenReceiver);
        getContentResolver().unregisterContentObserver(observer);
        worker.getLooper().quitSafely();
        super.onDestroy();
    }
    @Override public IBinder onBind(Intent intent) { return null; }
}
