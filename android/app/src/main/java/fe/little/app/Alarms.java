package fe.little.app;

import android.app.*;
import android.content.*;
import java.time.*;

/** 两个闹钟：半夜记一次步数，晚上没做完运动就提醒。都不要求准点，系统会挑省电的时候叫醒。 */
public class Alarms extends BroadcastReceiver {
    private static final String NAG = "fe.little.app.NAG", MIDNIGHT = "fe.little.app.MIDNIGHT", CHANNEL = "nag";
    private static SharedPreferences prefs(Context c) { return c.getSharedPreferences("nag", Context.MODE_PRIVATE); }

    static void remember(Context c, int hour, boolean done) {
        if (hour < 0 || hour > 23) return;
        boolean moved = prefs(c).getInt("hour", 19) != hour;
        prefs(c).edit().putInt("hour", hour).putLong("done", done ? LocalDate.now().toEpochDay() : 0).apply();
        if (moved) plan(c);
    }
    static void plan(Context c) {
        c.getSystemService(NotificationManager.class).createNotificationChannel(new NotificationChannel(CHANNEL, c.getString(R.string.channel), NotificationManager.IMPORTANCE_DEFAULT));
        set(c, MIDNIGHT, next(LocalDateTime.now(), LocalTime.of(0, 1)));
        set(c, NAG, next(LocalDateTime.now(), LocalTime.of(prefs(c).getInt("hour", 19), 0)));
    }
    static LocalDateTime next(LocalDateTime now, LocalTime at) { LocalDateTime t = now.toLocalDate().atTime(at); return t.isAfter(now) ? t : t.plusDays(1); }
    private static void set(Context c, String what, LocalDateTime at) {
        PendingIntent p = PendingIntent.getBroadcast(c, 0, new Intent(c, Alarms.class).setAction(what), PendingIntent.FLAG_IMMUTABLE | PendingIntent.FLAG_UPDATE_CURRENT);
        c.getSystemService(AlarmManager.class).setAndAllowWhileIdle(AlarmManager.RTC_WAKEUP, at.atZone(ZoneId.systemDefault()).toInstant().toEpochMilli(), p);
    }
    @Override public void onReceive(Context c, Intent i) {
        plan(c);
        if (MIDNIGHT.equals(i.getAction())) { PendingResult r = goAsync(); Steps.sensor(c.getApplicationContext(), n -> r.finish()); }
        if (NAG.equals(i.getAction()) && prefs(c).getLong("done", 0) != LocalDate.now().toEpochDay()) {
            PendingIntent open = PendingIntent.getActivity(c, 0, new Intent(c, MainActivity.class), PendingIntent.FLAG_IMMUTABLE);
            c.getSystemService(NotificationManager.class).notify(1, new Notification.Builder(c, CHANNEL).setSmallIcon(R.drawable.notify).setContentTitle(c.getString(R.string.nag_title)).setContentText(c.getString(R.string.nag_text)).setContentIntent(open).setAutoCancel(true).build());
        }
    }
}
