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
    private Spinner clientSpinner;
    private final List<String[]> nets = new ArrayList<>();
    private final List<String> clients = new ArrayList<>();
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
        cap.setText("2. Поймать и подобрать");
        Button deauth = new Button(this);
        deauth.setText("3. Деауты");
        row.addView(cap); row.addView(deauth);
        root.addView(row);

        Button crack = new Button(this);
        crack.setText("4. Подобрать пароль");
        root.addView(crack);

        Button findClients = new Button(this);
        findClients.setText("5. Найти устройства в сети");
        root.addView(findClients);

        clientSpinner = new Spinner(this);
        root.addView(clientSpinner);

        LinearLayout row2 = new LinearLayout(this);
        row2.setOrientation(LinearLayout.HORIZONTAL);
        Button kickAll = new Button(this);
        kickAll.setText("6. Переподключить всех");
        Button kickOne = new Button(this);
        kickOne.setText("7. Переподключить это");
        row2.addView(kickAll); row2.addView(kickOne);
        root.addView(row2);

        LinearLayout row3 = new LinearLayout(this);
        row3.setOrientation(LinearLayout.HORIZONTAL);
        Button holdAll = new Button(this);
        holdAll.setText("8. Держать всех");
        Button holdOne = new Button(this);
        holdOne.setText("9. Держать это");
        Button stop = new Button(this);
        stop.setText("10. Стоп");
        row3.addView(holdAll); row3.addView(holdOne); row3.addView(stop);
        root.addView(row3);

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
            runAsync("auto " + n[0] + " " + n[2] + " 60 /data/local/tmp/capauto.pcap", 900, null);
        });
        deauth.setOnClickListener(v -> {
            String[] n = selected();
            if (n == null) { log.setText("Сначала выбери сеть"); return; }
            runAsync("deauth " + n[0] + " 20", 90, null);
        });
        findClients.setOnClickListener(v -> {
            String[] n = selected();
            if (n == null) { log.setText("Сначала выбери сеть"); return; }
            runAsync("clients " + n[0] + " " + n[2] + " 20", 120, this::fillClients);
        });
        kickAll.setOnClickListener(v -> {
            String[] n = selected();
            if (n == null) { log.setText("Сначала выбери сеть"); return; }
            runAsync("kickall " + n[0] + " " + join(clients) + " 5", 150, null);
        });
        kickOne.setOnClickListener(v -> {
            String[] n = selected();
            if (n == null || clientSpinner == null || clientSpinner.getSelectedItemPosition() < 0) {
                log.setText("Сначала найди устройства"); return;
            }
            String mac = clients.get(clientSpinner.getSelectedItemPosition());
            runAsync("kick " + n[0] + " " + mac + " 10", 150, null);
        });
        holdAll.setOnClickListener(v -> {
            String[] n = selected();
            if (n == null) { log.setText("Сначала выбери сеть"); return; }
            runAsync("hold all " + n[0] + " " + join(clients) + " 600", 660, null);
        });
        holdOne.setOnClickListener(v -> {
            String[] n = selected();
            if (n == null || clientSpinner == null || clientSpinner.getSelectedItemPosition() < 0) {
                log.setText("Сначала найди устройства"); return;
            }
            String mac = clients.get(clientSpinner.getSelectedItemPosition());
            runAsync("hold one " + n[0] + " " + mac + " 600", 660, null);
        });
        stop.setOnClickListener(v -> {
            try {
                File f = new File(appDir(), "stop");
                FileWriter w = new FileWriter(f);
                w.write("1"); w.close();
                log.setText("Стоп-сигнал отправлен");
            } catch (Exception ex) { log.setText("EXC: " + ex); }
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

    private String join(List<String> l) {
        StringBuilder sb = new StringBuilder();
        for (int i = 0; i < l.size(); i++) { if (i > 0) sb.append(','); sb.append(l.get(i)); }
        if (sb.length() == 0) sb.append("none");
        return sb.toString();
    }

    private void fillClients(String out) {
        clients.clear();
        List<String> labels = new ArrayList<>();
        for (String line : out.split("\n")) {
            String t = line.trim();
            if (t.matches("[0-9a-fA-F]{2}(:[0-9a-fA-F]{2}){5}")) {
                clients.add(t);
                labels.add(t);
            }
        }
        ArrayAdapter<String> ad = new ArrayAdapter<>(this,
            android.R.layout.simple_spinner_item, labels);
        ad.setDropDownViewResource(android.R.layout.simple_spinner_dropdown_item);
        clientSpinner.setAdapter(ad);
        if (clients.isEmpty()) log.setText("Устройства не найдены\n" + out);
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
