package fe.little.app;

import android.annotation.SuppressLint;
import android.bluetooth.*;
import android.bluetooth.le.*;
import android.content.Context;
import android.os.Build;
import android.os.Handler;
import android.os.Looper;
import android.os.ParcelUuid;
import java.util.List;
import java.util.UUID;

/** 找到板子、连上、一帧一帧收发。帧的内容由页面里的 link.js 处理。所有状态只在主线程上动。 */
@SuppressLint("MissingPermission") // MainActivity 先问过权限才调用
final class Ble {
    interface Listener { void opened(int max); void failed(String why); void sent(boolean ok); void frame(byte[] d); void closed(); }
    private static UUID id(int n) { return UUID.fromString("6c666531-1c5a-4d0e-9a57-0c617400000" + n); }
    private static final UUID SERVICE = id(1), RX = id(2), TX = id(3), NOTIFY = UUID.fromString("00002902-0000-1000-8000-00805f9b34fb");
    private final Context context;
    private final Listener on;
    private final Handler main = new Handler(Looper.getMainLooper());
    private final BluetoothAdapter adapter;
    private BluetoothLeScanner scanner;
    private BluetoothGatt gatt;
    private BluetoothGattCharacteristic rx;
    private boolean ready, opening;
    private int max = 20;

    Ble(Context c, Listener l) { context = c.getApplicationContext(); on = l; adapter = c.getSystemService(BluetoothManager.class).getAdapter(); }

    void open() {
        close();
        if (adapter == null) { on.failed("这台手机没有蓝牙"); return; }
        if (!adapter.isEnabled()) { on.failed("手机的蓝牙没有打开"); return; }
        scanner = adapter.getBluetoothLeScanner();
        if (scanner == null) { on.failed("手机的蓝牙没有打开"); return; }
        opening = true;
        scanner.startScan(List.of(new ScanFilter.Builder().setServiceUuid(new ParcelUuid(SERVICE)).build()), new ScanSettings.Builder().setScanMode(ScanSettings.SCAN_MODE_LOW_LATENCY).build(), found);
        main.postDelayed(late, 15000);
    }
    private final Runnable late = () -> { if (opening) fail(gatt == null ? "没找到板子，靠近一点，确认它开着" : "连接太久没有完成，再试一次"); };
    private final ScanCallback found = new ScanCallback() {
        @Override public void onScanResult(int type, ScanResult r) { main.post(() -> {
            if (!opening || gatt != null) return;
            stopScan();
            gatt = r.getDevice().connectGatt(context, false, talk, BluetoothDevice.TRANSPORT_LE);
        }); }
        @Override public void onScanFailed(int code) { main.post(() -> { if (opening) fail("搜索失败（" + code + "），关掉蓝牙再打开试试"); }); }
    };
    private void stopScan() { if (scanner != null && adapter.isEnabled()) scanner.stopScan(found); scanner = null; }
    private void fail(String why) { close(); on.failed(why); }

    private final BluetoothGattCallback talk = new BluetoothGattCallback() {
        @Override public void onConnectionStateChange(BluetoothGatt g, int status, int state) { main.post(() -> {
            if (g != gatt) return;
            if (state == BluetoothProfile.STATE_CONNECTED) {
                g.requestConnectionPriority(BluetoothGatt.CONNECTION_PRIORITY_HIGH); /* 甩板子要跟手 */
                if (!g.requestMtu(247)) g.discoverServices();
            } else if (state == BluetoothProfile.STATE_DISCONNECTED) {
                boolean was = ready;
                close();
                if (was) on.closed(); else on.failed("连接断开了（" + status + "）");
            }
        }); }
        @Override public void onMtuChanged(BluetoothGatt g, int mtu, int status) { main.post(() -> {
            if (g != gatt) return;
            if (status == BluetoothGatt.GATT_SUCCESS) max = Math.min(244, mtu - 3);
            if (!ready) g.discoverServices();
        }); }
        @Override public void onServicesDiscovered(BluetoothGatt g, int status) { main.post(() -> {
            if (g != gatt) return;
            BluetoothGattService s = g.getService(SERVICE);
            BluetoothGattCharacteristic tx = s == null ? null : s.getCharacteristic(TX);
            rx = s == null ? null : s.getCharacteristic(RX);
            BluetoothGattDescriptor d = tx == null ? null : tx.getDescriptor(NOTIFY);
            if (rx == null || d == null) { fail("板子的程序对不上，请更新固件"); return; }
            g.setCharacteristicNotification(tx, true);
            if (!write(g, d)) fail("没能打开板子的通知");
        }); }
        @Override public void onDescriptorWrite(BluetoothGatt g, BluetoothGattDescriptor d, int status) { main.post(() -> {
            if (g != gatt || !NOTIFY.equals(d.getUuid())) return;
            if (status != BluetoothGatt.GATT_SUCCESS) { fail("没能打开板子的通知"); return; }
            ready = true; opening = false;
            main.removeCallbacks(late);
            on.opened(max);
        }); }
        @Override public void onCharacteristicWrite(BluetoothGatt g, BluetoothGattCharacteristic c, int status) { main.post(() -> { if (g == gatt) on.sent(status == BluetoothGatt.GATT_SUCCESS); }); }
        @Override public void onCharacteristicChanged(BluetoothGatt g, BluetoothGattCharacteristic c, byte[] v) { byte[] d = v.clone(); main.post(() -> { if (g == gatt) on.frame(d); }); }
        @SuppressWarnings("deprecation") @Override public void onCharacteristicChanged(BluetoothGatt g, BluetoothGattCharacteristic c) { if (Build.VERSION.SDK_INT < 33) onCharacteristicChanged(g, c, c.getValue()); }
    };
    @SuppressWarnings("deprecation") private static boolean write(BluetoothGatt g, BluetoothGattDescriptor d) {
        if (Build.VERSION.SDK_INT >= 33) return g.writeDescriptor(d, BluetoothGattDescriptor.ENABLE_NOTIFICATION_VALUE) == BluetoothStatusCodes.SUCCESS;
        d.setValue(BluetoothGattDescriptor.ENABLE_NOTIFICATION_VALUE);
        return g.writeDescriptor(d);
    }
    /** 一次只发一帧，页面等到 sent 才发下一帧。 */
    @SuppressWarnings("deprecation") void send(byte[] d) {
        boolean ok = false;
        if (ready && Build.VERSION.SDK_INT >= 33) ok = gatt.writeCharacteristic(rx, d, BluetoothGattCharacteristic.WRITE_TYPE_DEFAULT) == BluetoothStatusCodes.SUCCESS;
        else if (ready) { rx.setWriteType(BluetoothGattCharacteristic.WRITE_TYPE_DEFAULT); rx.setValue(d); ok = gatt.writeCharacteristic(rx); }
        if (!ok) on.sent(false);
    }
    void close() {
        main.removeCallbacks(late);
        opening = ready = false;
        max = 20;
        if (adapter != null) stopScan();
        if (gatt != null) { gatt.disconnect(); gatt.close(); gatt = null; }
        rx = null;
    }
}
