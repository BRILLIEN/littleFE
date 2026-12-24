package fe.little.app;

import static org.junit.Assert.*;
import static org.robolectric.Shadows.shadowOf;
import android.app.NotificationManager;
import android.bluetooth.*;
import android.bluetooth.le.*;
import android.content.Context;
import android.content.Intent;
import android.net.Uri;
import android.os.Looper;
import android.webkit.*;
import java.nio.charset.StandardCharsets;
import java.time.*;
import java.util.*;
import org.junit.*;
import org.junit.runner.RunWith;
import org.robolectric.*;
import org.robolectric.android.controller.ActivityController;
import org.robolectric.annotation.Config;
import org.robolectric.shadow.api.Shadow;
import org.robolectric.shadows.*;

@RunWith(RobolectricTestRunner.class) @Config(sdk = {31, 34})
public class AppTest {
    private final Context c = RuntimeEnvironment.getApplication();

    private static WebResourceRequest get(String url) {
        return new WebResourceRequest() {
            public Uri getUrl() { return Uri.parse(url); } public boolean isForMainFrame() { return true; } public boolean isRedirect() { return false; }
            public boolean hasGesture() { return false; } public String getMethod() { return "GET"; } public Map<String, String> getRequestHeaders() { return Map.of(); }
        };
    }
    @Test public void startsAndServesOnlyItsPage() throws Exception {
        try (ActivityController<MainActivity> a = Robolectric.buildActivity(MainActivity.class)) {
            a.setup();
            WebView w = (WebView) ((android.view.ViewGroup) a.get().findViewById(android.R.id.content)).getChildAt(0);
            ShadowWebView sw = shadowOf(w);
            assertEquals("https://littlefe.invalid/app.html", sw.getLastLoadedUrl());
            assertNotNull(sw.getJavascriptInterface("Native"));
            WebViewClient v = sw.getWebViewClient();
            String page = new String(v.shouldInterceptRequest(w, get("https://littlefe.invalid/app.html#sport")).getData().readAllBytes(), StandardCharsets.UTF_8);
            assertTrue(page.contains("nativeWire") && page.contains("NATIVE.bleOpen"));
            assertEquals(404, v.shouldInterceptRequest(w, get("https://example.com/app.html")).getStatusCode());
            v.onReceivedError(w, get("https://littlefe.invalid/app.html"), null);
            assertTrue(sw.getLastLoadDataWithBaseURL().data.contains("nativeWire"));
            assertTrue(v.shouldOverrideUrlLoading(w, get("https://example.com/")));
            assertTrue(shadowOf((android.app.AlarmManager) c.getSystemService(Context.ALARM_SERVICE)).getScheduledAlarms().size() == 2);
            a.pause().stop().restart().start().resume();
        }
    }
    @Test public void remindsOnlyWhenNotDone() {
        ShadowApplication.getInstance().grantPermissions("android.permission.POST_NOTIFICATIONS");
        ShadowNotificationManager n = shadowOf((NotificationManager) c.getSystemService(Context.NOTIFICATION_SERVICE));
        Intent nag = new Intent(c, Alarms.class).setAction("fe.little.app.NAG");
        Alarms.remember(c, 20, true); new Alarms().onReceive(c, nag); assertEquals(0, n.size());
        Alarms.remember(c, 20, false); new Alarms().onReceive(c, nag); assertEquals(1, n.size());
    }
    @Test public void stepsWithoutPermissionSayNothing() {
        List<Object> got = new ArrayList<>();
        Steps.today(c, got::add);
        assertTrue(got.get(0).toString().contains("\"from\":\"\""));
    }
    @Test public void talksToTheBoard() {
        ShadowApplication.getInstance().grantPermissions("android.permission.BLUETOOTH_SCAN", "android.permission.BLUETOOTH_CONNECT");
        List<String> log = new ArrayList<>();
        BluetoothAdapter ad = c.getSystemService(BluetoothManager.class).getAdapter();
        shadowOf(ad).setEnabled(false);
        Ble b = new Ble(c, new Ble.Listener() {
            public void opened(int m) { log.add("open " + m); } public void failed(String w) { log.add("fail " + w); } public void sent(boolean ok) { log.add("sent " + ok); }
            public void frame(byte[] d) { log.add("frame " + d.length); } public void closed() { log.add("closed"); }
        });
        b.open(); assertEquals("fail 手机的蓝牙没有打开", log.get(0)); log.clear();
        shadowOf(ad).setEnabled(true); shadowOf(ad).setState(BluetoothAdapter.STATE_ON);
        b.open(); shadowOf(Looper.getMainLooper()).idleFor(Duration.ofSeconds(16));
        assertTrue(log.toString(), log.size() == 1 && log.get(0).startsWith("fail 没找到板子")); log.clear();
        b.send(new byte[]{1, 2}); assertEquals("[sent false]", log.toString()); log.clear();
        /* 找到板子，一直走到能收发 */
        b.open();
        BluetoothDevice dev = ShadowBluetoothDevice.newInstance("AA:BB:CC:DD:EE:01");
        ShadowBluetoothLeScanner sc = Shadow.extract(ad.getBluetoothLeScanner());
        assertEquals(1, sc.getScanCallbacks().size());
        sc.getScanCallbacks().iterator().next().onScanResult(1, new ScanResult(dev, null, -50, 0));
        shadowOf(Looper.getMainLooper()).idle();
        assertEquals(0, sc.getScanCallbacks().size());
        BluetoothGatt g = shadowOf(dev).getBluetoothGatts().get(0);
        BluetoothGattCallback cb = ((ShadowBluetoothGatt) Shadow.extract(g)).getGattCallback();
        cb.onMtuChanged(g, 517, 0);
        cb.onServicesDiscovered(g, 0); shadowOf(Looper.getMainLooper()).idle();
        assertEquals("[fail 板子的程序对不上，请更新固件]", log.toString()); log.clear();
        cb.onConnectionStateChange(g, 0, BluetoothProfile.STATE_DISCONNECTED); shadowOf(Looper.getMainLooper()).idle();
        assertTrue(log.isEmpty()); /* 关掉以后迟到的消息不算 */
    }
}
