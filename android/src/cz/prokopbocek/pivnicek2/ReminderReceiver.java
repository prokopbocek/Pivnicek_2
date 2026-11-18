// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

package cz.prokopbocek.pivnicek2;

import android.Manifest;
import android.app.Activity;
import android.app.ActivityManager;
import android.app.AlarmManager;
import android.app.Notification;
import android.app.NotificationChannel;
import android.app.NotificationManager;
import android.app.PendingIntent;
import android.content.BroadcastReceiver;
import android.content.Context;
import android.content.Intent;
import android.content.pm.PackageManager;
import android.os.Build;

// The reminders of a missed beer (SPEC.MD 3.16). The application schedules up to three alarms (schedule()); every
// alarm is received here, without Qt running, and posts a notification whose tap brings the application to the front.
// The reminders work only while the application is in the recent apps (3.17 point 4): ReminderService cancels them when
// the user dismisses it, and onReceive() posts nothing when it is not there any more.
public class ReminderReceiver extends BroadcastReceiver {
    private static final String CHANNEL_ID = "reminders";
    private static final String EXTRA_TEXT = "text";
    private static final String EXTRA_CHANNEL_NAME = "channelName";
    private static final int NOTIFICATION_ID = 1;
    private static final int MAX_ALARMS = 3;
    private static final int PERMISSION_REQUEST_CODE = 0x504E;

    // Sets the alarm number `index` (1 ... 3) for `triggerAtMs` (milliseconds since the epoch). It is inexact and
    // allowed while idle, so no exact-alarm permission is needed.
    public static void schedule(Context context, int index, long triggerAtMs, String text, String channelName) {
        AlarmManager alarms = context.getSystemService(AlarmManager.class);
        Intent intent = new Intent(context, ReminderReceiver.class);
        intent.putExtra(EXTRA_TEXT, text);
        intent.putExtra(EXTRA_CHANNEL_NAME, channelName);
        PendingIntent pending = PendingIntent.getBroadcast(context, index, intent,
                PendingIntent.FLAG_UPDATE_CURRENT | PendingIntent.FLAG_IMMUTABLE);
        alarms.setAndAllowWhileIdle(AlarmManager.RTC_WAKEUP, triggerAtMs, pending);
        ReminderService.start(context);
    }

    // Cancels the alarms that are set
    public static void cancelAlarms(Context context) {
        AlarmManager alarms = context.getSystemService(AlarmManager.class);
        for (int index = 1; index <= MAX_ALARMS; ++index) {
            Intent intent = new Intent(context, ReminderReceiver.class);
            PendingIntent pending = PendingIntent.getBroadcast(context, index, intent,
                    PendingIntent.FLAG_NO_CREATE | PendingIntent.FLAG_IMMUTABLE);
            if (pending != null) {
                alarms.cancel(pending);
                pending.cancel();
            }
        }
    }

    // Cancels the alarms and removes the notification that is shown
    public static void cancelAll(Context context) {
        cancelAlarms(context);
        context.getSystemService(NotificationManager.class).cancel(NOTIFICATION_ID);
        ReminderService.stop(context);
    }

    // Asks for POST_NOTIFICATIONS (Android 13 and newer) when it is not granted; the answer is not awaited
    public static void requestPermission(Activity activity) {
        if (Build.VERSION.SDK_INT < Build.VERSION_CODES.TIRAMISU)
            return;
        if (activity.checkSelfPermission(Manifest.permission.POST_NOTIFICATIONS) == PackageManager.PERMISSION_GRANTED)
            return;
        activity.requestPermissions(new String[] {Manifest.permission.POST_NOTIFICATIONS}, PERMISSION_REQUEST_CODE);
    }

    // True while the application has a task in the recent apps (running or minimized); false after the user swiped it away
    private static boolean hasTask(Context context) {
        ActivityManager activities = context.getSystemService(ActivityManager.class);
        return !activities.getAppTasks().isEmpty();
    }

    @Override
    public void onReceive(Context context, Intent intent) {
        // The application was dismissed (the service may not have been told): the alarm is dropped
        if (!hasTask(context)) {
            cancelAll(context);
            return;
        }

        NotificationManager manager = context.getSystemService(NotificationManager.class);
        // Without the permission (or when the user switched the notifications off) nothing is shown
        if (!manager.areNotificationsEnabled())
            return;

        String channelName = intent.getStringExtra(EXTRA_CHANNEL_NAME);
        manager.createNotificationChannel(new NotificationChannel(CHANNEL_ID,
                channelName != null ? channelName : "Reminders", NotificationManager.IMPORTANCE_DEFAULT));

        // The launcher intent: the running instance is brought to the front, otherwise the application starts
        Intent launch = context.getPackageManager().getLaunchIntentForPackage(context.getPackageName());
        PendingIntent open = PendingIntent.getActivity(context, 0, launch,
                PendingIntent.FLAG_UPDATE_CURRENT | PendingIntent.FLAG_IMMUTABLE);

        int icon = context.getResources().getIdentifier("ic_launcher_monochrome", "drawable", context.getPackageName());
        Notification notification = new Notification.Builder(context, CHANNEL_ID)
                .setSmallIcon(icon != 0 ? icon : android.R.drawable.ic_dialog_info)
                .setContentTitle(intent.getStringExtra(EXTRA_TEXT))
                .setContentIntent(open)
                .setAutoCancel(true)
                .build();
        // One notification: a later reminder of the series replaces an earlier one that was not dismissed
        manager.notify(NOTIFICATION_ID, notification);
    }
}
