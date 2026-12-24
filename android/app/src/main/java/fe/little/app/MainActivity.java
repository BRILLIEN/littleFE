package fe.little.app;

import android.app.Activity;
import android.app.AlertDialog;
import android.content.Intent;
import android.content.pm.PackageManager;
import android.os.Build;
import android.os.Bundle;
import android.os.FileUtils;
import android.util.Base64;
import android.util.SparseArray;
import android.webkit.JavascriptInterface;
import android.webkit.WebResourceError;
import android.webkit.WebResourceRequest;
import android.webkit.WebResourceResponse;
import android.webkit.WebView;
import android.webkit.WebViewClient;
import java.io.ByteArrayInputStream;
import java.io.ByteArrayOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.nio.charset.StandardCharsets;
import java.util.ArrayList;
import java.util.List;
import org.json.JSONObject;

/** 外壳：界面和规则都在 web/app.html 里，这里只补网页做不到的事：蓝牙、步数、通知。 */
public class MainActivity extends Activity {
    private static final String HOST = "littlefe.invalid", PAGE = "https://" + HOST + "/app.html";
    private WebView web;
    private Ble ble;
    private final SparseArray<Runnable> waiting = new SparseArray<>();
    private int nextRequest = 1;
    private boolean retried;

    @Override protected void onCreate(Bundle state) {
        super.onCreate(state);
        web = new WebView(this);
        web.getSettings().setJavaScriptEnabled(true);
        web.getSettings().setDomStorageEnabled(true);
        web.getSettings().setAllowFileAccess(false);
        web.getSettings().setTextZoom(100);
        web.setBackgroundColor(getColor(R.color.night));
        web.setWebViewClient(new WebViewClient() {
            @Override public WebResourceResponse shouldInterceptRequest(WebView v, WebResourceRequest r) {
                if (PAGE.equals(r.getUrl().buildUpon().fragment(null).build().toString())) {
                    try { return new WebResourceResponse("text/html", "utf-8", getAssets().open("app.html")); } catch (IOException e) { /* 下面返回空的 */ }
                }
                return new WebResourceResponse("text/plain", "utf-8", 404, "Not Found", null, new ByteArrayInputStream(new byte[0]));
            }
            @Override public void onReceivedError(WebView v, WebResourceRequest r, WebResourceError e) {
                if (!r.isForMainFrame() || retried) return; /* 万一上面的办法在某个系统上不灵，直接把内容塞进去 */
                retried = true;
                try (InputStream in = getAssets().open("app.html"); ByteArrayOutputStream out = new ByteArrayOutputStream()) { FileUtils.copy(in, out); v.loadDataWithBaseURL(PAGE, new String(out.toByteArray(), StandardCharsets.UTF_8), "text/html", "utf-8", null); } catch (IOException x) { throw new IllegalStateException(x); }
            }
            @Override public boolean shouldOverrideUrlLoading(WebView v, WebResourceRequest r) { return !HOST.equals(r.getUrl().getHost()); }
        });
        web.addJavascriptInterface(new Bridge(), "Native");
        ble = new Ble(this, new Ble.Listener() {
            @Override public void opened(int max) { js("opened", max); }
            @Override public void failed(String why) { js("failed", why); }
            @Override public void sent(boolean ok) { js("sent", ok); }
            @Override public void frame(byte[] d) { js("frame", Base64.encodeToString(d, Base64.NO_WRAP)); }
            @Override public void closed() { js("closed"); }
        });
        setContentView(web);
        web.loadUrl(PAGE);
        Alarms.plan(this);
        explain(getIntent());
    }
    @Override protected void onNewIntent(Intent i) { super.onNewIntent(i); explain(i); }
    private void explain(Intent i) {
        if ("android.intent.action.VIEW_PERMISSION_USAGE".equals(i.getAction())) new AlertDialog.Builder(this).setMessage(R.string.privacy).setPositiveButton(android.R.string.ok, null).show();
    }
    @Override protected void onResume() { super.onResume(); js("resumed"); }
    @Override protected void onDestroy() { ble.close(); web.destroy(); super.onDestroy(); }
    @Override public void onBackPressed() {
        web.evaluateJavascript("location.hash.length>1&&location.hash!=='#house'?(location.hash='house',true):false", r -> { if (!"true".equals(r)) moveTaskToBack(true); });
    }

    /** 调用页面里的 nativeEvent(name, value)。 */
    private void js(String name, Object... value) {
        String arg = value.length == 0 ? "null" : value[0] instanceof String ? JSONObject.quote((String) value[0]) : String.valueOf(value[0]);
        runOnUiThread(() -> web.evaluateJavascript("self.nativeEvent&&nativeEvent('" + name + "'," + arg + ")", null));
    }
    boolean allowed(String p) { return checkSelfPermission(p) == PackageManager.PERMISSION_GRANTED; }
    /** 缺哪个权限问哪个；不管答应没有，都接着做 then，由它自己再看一次。 */
    private void ask(Runnable then, String... wanted) {
        runOnUiThread(() -> {
            List<String> need = new ArrayList<>();
            for (String p : wanted) if (!allowed(p)) need.add(p);
            if (need.isEmpty()) { then.run(); return; }
            int code = nextRequest++;
            waiting.put(code, then);
            requestPermissions(need.toArray(new String[0]), code);
        });
    }
    @Override public void onRequestPermissionsResult(int code, String[] p, int[] r) {
        super.onRequestPermissionsResult(code, p, r);
        Runnable then = waiting.get(code);
        waiting.remove(code);
        if (then != null) then.run();
    }

    /** 页面能调用的全部功能。这个 WebView 只会打开安装包里的那一页。 */
    private class Bridge {
        @JavascriptInterface public void bleOpen() {
            String[] p = {"android.permission.BLUETOOTH_SCAN", "android.permission.BLUETOOTH_CONNECT"};
            ask(() -> { if (allowed(p[0]) && allowed(p[1])) ble.open(); else js("failed", "没有给蓝牙权限"); }, p);
        }
        @JavascriptInterface public void bleSend(String b64) { byte[] d = Base64.decode(b64, Base64.NO_WRAP); runOnUiThread(() -> ble.send(d)); }
        @JavascriptInterface public void bleClose() { runOnUiThread(ble::close); }
        /** 结果由 nativeEvent("steps", {steps, minutes, from}) 送回。asking 为 false 时不弹权限框。 */
        @JavascriptInterface public void steps(boolean asking) {
            Runnable read = () -> Steps.today(MainActivity.this, r -> js("steps", r));
            if (!asking) { runOnUiThread(read); return; }
            if (Build.VERSION.SDK_INT >= 34) ask(read, Steps.READ_STEPS, Steps.READ_EXERCISE, Steps.SENSOR);
            else ask(read, Steps.SENSOR);
        }
        /** 每天几点催；今天做完了没有。 */
        @JavascriptInterface public void remind(int hour, boolean done) { Alarms.remember(MainActivity.this, hour, done); }
        @JavascriptInterface public boolean canNotify() { return Build.VERSION.SDK_INT < 33 || allowed("android.permission.POST_NOTIFICATIONS"); }
        @JavascriptInterface public void askNotify() { if (Build.VERSION.SDK_INT >= 33) ask(() -> js("resumed"), "android.permission.POST_NOTIFICATIONS"); }
        @JavascriptInterface public void awake(boolean on) {
            runOnUiThread(() -> { if (on) getWindow().addFlags(android.view.WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON); else getWindow().clearFlags(android.view.WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON); });
        }
    }
}
