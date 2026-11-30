package org.roofvsfox.s10ctl;

import android.app.Activity;
import android.os.Bundle;
import android.widget.*;
import android.view.View;
import android.graphics.Color;
import java.io.*;
import java.util.ArrayList;
import java.util.List;
import java.io.File;
import java.io.FileReader;
import java.io.FileWriter;
import android.util.Log;

public class MainActivity extends Activity {
    private TextView log;
    private Spinner spinner;
    private final List<String[]> nets = new ArrayList<>();
    private static final String SCRIPT = "/data/local/tmp/s10ctl.sh";

    @Override protected void onCreate(Bundle b) {
        super.onCreate(b);
        LinearLayout root = new LinearLayout(this);
        root.setOrientation(LinearLayout.VERTICAL);
        int pad = (int)(12 * getResources().getDisplayMetrics().density);
        root.setPadding(pad, pad, pad, pad);

        Button scan = new Button(this);
        scan.setText("1. Сканировать сети");
        root.addView(scan);

        spinner = new Spinner(this);
        root.addView(spinner);

        LinearLayout row = new LinearLayout(this);
        row.setOrientation(LinearLayout.HORIZONTAL);
        Button cap = new Button(this);
        cap.setText("2. Поймать рукопожатие");
        Button deauth = new Button(this);
        deauth.setText("3. Деауты");
        row.addView(cap); row.addView(deauth);
        root.addView(row);

        Button crack = new Button(this);
        crack.setText("4. Подобрать пароль");
        root.addView(crack);

        log = new TextView(this);
        log.setTextColor(Color.WHITE);
        log.setTextSize(11);
        log.setBackgroundColor(Color.BLACK);
        ScrollView sc = new ScrollView(this);
        sc.addView(log);
        root.addView(sc, new LinearLayout.LayoutParams(
            LinearLayout.LayoutParams.MATCH_PARENT, 0, 1f));

        setContentView(root);

        scan.setOnClickListener(v -> runAsync("scan", 150, this::fillNets));
        cap.setOnClickListener(v -> {
            String[] n = selected();
            if (n == null) { log.setText("Сначала выбери сеть"); return; }
            runAsync("capture " + n[0] + " " + n[2] + " 90 /data/local/tmp/cap.pcap", 200, null);
        });
        deauth.setOnClickListener(v -> {
            String[] n = selected();
            if (n == null) { log.setText("Сначала выбери сеть"); return; }
            runAsync("deauth " + n[0] + " 20", 90, null);
        });
        crack.setOnClickListener(v -> {
            String[] n = selected();
            if (n == null) { log.setText("Сначала выбери сеть"); return; }
            runAsync("crack /data/local/tmp/cap.pcap " + n[0], 600, null);
        });
    }

    private String[] selected() {
        if (nets.isEmpty() || spinner.getSelectedItemPosition() < 0) return null;
        return nets.get(spinner.getSelectedItemPosition());
    }

    private void fillNets(String out) {
        nets.clear();
        List<String> labels = new ArrayList<>();
        for (String line : out.split("\n")) {
            String[] p = line.trim().split("\\|");
            if (p.length < 3) continue;
            String ch = p[2].replace("ch=", "");
            nets.add(new String[]{p[0], p[1], ch});
            labels.add(p[1] + "  (" + p[0] + ", ch " + ch + ")");
        }
        ArrayAdapter<String> ad = new ArrayAdapter<>(this,
            android.R.layout.simple_spinner_item, labels);
        ad.setDropDownViewResource(android.R.layout.simple_spinner_dropdown_item);
        spinner.setAdapter(ad);
        if (nets.isEmpty()) log.setText("Сети не найдены\n" + out);
    }

    private void runAsync(String cmd, java.util.function.Consumer<String> done) {
        runAsync(cmd, 180, done);
    }
    private void runAsync(String cmd, int timeout, java.util.function.Consumer<String> done) {
        log.setText("$ " + cmd + "\n...");
        new Thread(() -> {
            String out = exec(cmd, timeout);
            runOnUiThread(() -> {
                if (done != null) done.accept(out);
                log.append("\n" + out);
            });
        }).start();
    }

    private File appDir() {
        File d = getExternalFilesDir(null);
        if (d == null) d = new File("/sdcard/Android/data/org.roofvsfox.s10ctl/files");
        d.mkdirs();
        return d;
    }

    private String exec(String cmd) { return exec(cmd, 180); }

    private String exec(String cmd, int timeoutSec) {
        File dir = appDir();
        File out = new File(dir, "out");
        File req = new File(dir, "cmd");
        out.delete();
        try {
            FileWriter w = new FileWriter(req);
            w.write(cmd);
            w.close();
        } catch (Exception ex) { return "EXC: " + ex; }
        long deadline = System.currentTimeMillis() + timeoutSec * 1000L;
        while (System.currentTimeMillis() < deadline) {
            if (out.exists()) {
                try {
                    StringBuilder sb = new StringBuilder();
                    BufferedReader r = new BufferedReader(new FileReader(out));
                    String l;
                    while ((l = r.readLine()) != null) sb.append(l).append('\n');
                    r.close();
                    out.delete();
                    return sb.toString();
                } catch (Exception ex) { return "EXC: " + ex; }
            }
            try { Thread.sleep(500); } catch (InterruptedException ie) {}
        }
        return "TIMEOUT: команда не завершилась";
    }
}
