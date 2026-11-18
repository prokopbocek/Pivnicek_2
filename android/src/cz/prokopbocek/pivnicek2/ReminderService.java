// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

package cz.prokopbocek.pivnicek2;

import android.app.Service;
import android.content.Context;
import android.content.Intent;
import android.os.IBinder;

// Keeps a small started service while reminders are scheduled, so that the system tells the application when the user
// dismisses it from the recent apps (SPEC.MD 3.17 point 4): stopWithTask="false" in the manifest keeps the service alive
// after the task is removed and onTaskRemoved() cancels the alarms and the notification that is shown. The service does
// nothing else. Some vendors do not call onTaskRemoved(); ReminderReceiver therefore checks the recent apps as well.
public class ReminderService extends Service {
    public static void start(Context context) {
        try {
            context.startService(new Intent(context, ReminderService.class));
        } catch (IllegalStateException e) {
            // Not allowed while the application is in the background; the receiver still checks the recent apps
        }
    }

    public static void stop(Context context) {
        context.stopService(new Intent(context, ReminderService.class));
    }

    @Override
    public int onStartCommand(Intent intent, int flags, int startId) {
        // Not restarted by the system after it was killed: there would be nothing to watch
        return START_NOT_STICKY;
    }

    @Override
    public void onTaskRemoved(Intent rootIntent) {
        ReminderReceiver.cancelAll(this);
        stopSelf();
    }

    @Override
    public IBinder onBind(Intent intent) {
        return null;
    }
}
