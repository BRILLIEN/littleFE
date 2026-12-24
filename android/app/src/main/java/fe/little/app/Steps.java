package fe.little.app;

import android.content.Context;
import android.content.SharedPreferences;
import android.content.pm.PackageManager;
import android.hardware.*;
import android.health.connect.*;
import android.health.connect.datatypes.ExerciseSessionRecord;
import android.health.connect.datatypes.StepsRecord;
import android.os.Build;
import android.os.Handler;
import android.os.Looper;
import android.os.OutcomeReceiver;
import java.time.*;
import java.util.function.Consumer;

/** 今天走了多少步。Health Connect 和手机自带的计步传感器都问，取多的那个。 */
final class Steps {
    static final String READ_STEPS = "android.permission.health.READ_STEPS", READ_EXERCISE = "android.permission.health.READ_EXERCISE", SENSOR = "android.permission.ACTIVITY_RECOGNITION";
    private static boolean may(Context c, String p) { return c.checkSelfPermission(p) == PackageManager.PERMISSION_GRANTED; }

    /** 给页面一段 JSON。没有任何来源时 from 为空。 */
    static void today(Context c, Consumer<Object> done) {
        sensor(c, own -> {
            if (Build.VERSION.SDK_INT >= 34 && may(c, READ_STEPS)) Health.today(c, (steps, minutes) -> done.accept(json(Math.max(own, steps), minutes, own > steps ? "sensor" : "health")));
            else done.accept(json(Math.max(0, own), 0, own < 0 ? "" : "sensor"));
        });
    }
    private static Object json(long steps, long minutes, String from) {
        try { return new org.json.JSONObject().put("steps", steps).put("minutes", minutes).put("from", from); } catch (org.json.JSONException e) { throw new IllegalStateException(e); }
    }

    /* 计步芯片给的是开机以来的总数。记住每天第一次看到的数，减掉它就是今天的。
       半夜的闹钟会来看一次；被系统拦掉的话，当天就从第一次打开 App 算起，只会少算。 */
    static void sensor(Context c, Consumer<Integer> done) {
        SensorManager m = c.getSystemService(SensorManager.class);
        Sensor s = m.getDefaultSensor(Sensor.TYPE_STEP_COUNTER);
        if (s == null || !may(c, SENSOR)) { done.accept(-1); return; }
        Handler h = new Handler(Looper.getMainLooper());
        SensorEventListener l = new SensorEventListener() {
            boolean over;
            void finish(int n) { if (over) return; over = true; m.unregisterListener(this); done.accept(n); }
            { h.postDelayed(() -> finish(saved(c)), 2500); }
            @Override public void onSensorChanged(SensorEvent e) { if (!over) finish(count(c, (long) e.values[0])); }
            @Override public void onAccuracyChanged(Sensor x, int a) { }
        };
        m.registerListener(l, s, SensorManager.SENSOR_DELAY_FASTEST, h);
    }
    private static SharedPreferences prefs(Context c) { return c.getSharedPreferences("steps", Context.MODE_PRIVATE); }
    private static int saved(Context c) { return prefs(c).getLong("day", 0) == LocalDate.now().toEpochDay() ? (int) prefs(c).getLong("today", 0) : 0; }
    private static int count(Context c, long total) {
        long day = LocalDate.now().toEpochDay(), last = prefs(c).getLong("last", total);
        int today = add(saved(c), prefs(c).getLong("day", 0) == day, last, total);
        prefs(c).edit().putLong("day", day).putLong("last", total).putLong("today", today).apply();
        return today;
    }
    /** 重启后总数会从 0 开始。 */
    static int add(int before, boolean sameDay, long last, long total) { return sameDay ? (int) (before + (total >= last ? total - last : total)) : 0; }

    interface Got { void got(long steps, long minutes); }
    @android.annotation.TargetApi(34) private static final class Health {
        static void today(Context c, Got done) {
            HealthConnectManager m = c.getSystemService(HealthConnectManager.class);
            if (m == null) { done.got(0, 0); return; }
            LocalTimeRangeFilter t = new LocalTimeRangeFilter.Builder().setStartTime(LocalDate.now().atStartOfDay()).setEndTime(LocalDateTime.now()).build();
            m.aggregate(new AggregateRecordsRequest.Builder<Long>(t).addAggregationType(StepsRecord.STEPS_COUNT_TOTAL).build(), c.getMainExecutor(), new OutcomeReceiver<AggregateRecordsResponse<Long>, HealthConnectException>() {
                @Override public void onResult(AggregateRecordsResponse<Long> r) { Long n = r.get(StepsRecord.STEPS_COUNT_TOTAL); workouts(c, m, t, n == null ? 0 : n, done); }
                @Override public void onError(HealthConnectException e) { workouts(c, m, t, 0, done); }
            });
        }
        private static void workouts(Context c, HealthConnectManager m, LocalTimeRangeFilter t, long steps, Got done) {
            if (!may(c, READ_EXERCISE)) { done.got(steps, 0); return; }
            m.readRecords(new ReadRecordsRequestUsingFilters.Builder<>(ExerciseSessionRecord.class).setTimeRangeFilter(t).build(), c.getMainExecutor(), new OutcomeReceiver<ReadRecordsResponse<ExerciseSessionRecord>, HealthConnectException>() {
                @Override public void onResult(ReadRecordsResponse<ExerciseSessionRecord> r) { long min = 0; for (ExerciseSessionRecord x : r.getRecords()) min += Duration.between(x.getStartTime(), x.getEndTime()).toMinutes(); done.got(steps, min); }
                @Override public void onError(HealthConnectException e) { done.got(steps, 0); }
            });
        }
    }
}
