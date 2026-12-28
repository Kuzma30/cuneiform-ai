package org.cuneiform.ocr;

import android.app.Activity;
import android.content.ClipData;
import android.content.ClipboardManager;
import android.content.Context;
import android.content.Intent;
import android.content.SharedPreferences;
import android.graphics.Bitmap;
import android.net.Uri;
import android.os.Bundle;
import android.os.Handler;
import android.os.Looper;
import android.provider.MediaStore;
import android.view.View;
import android.widget.ArrayAdapter;
import android.widget.Button;
import android.widget.CheckBox;
import android.widget.ImageView;
import android.widget.ProgressBar;
import android.widget.Spinner;
import android.widget.TextView;
import android.widget.Toast;

import androidx.core.content.FileProvider;

import java.io.File;
import java.io.FileInputStream;
import java.io.IOException;
import java.io.InputStream;
import java.io.OutputStream;
import java.nio.charset.StandardCharsets;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.List;
import java.util.Locale;
import java.util.TreeMap;
import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;

/**
 * One screen: a picture or PDF file (chosen, taken with the camera or shared
 * to the app) is read by Cuneiform; the text is shown, and the result, as
 * text, Word, searchable PDF or HTML, can be shared or saved.
 */
public class MainActivity extends Activity {
    private static final int PICK = 1, CAMERA = 2, SAVE = 3, PAGE = 4;

    /** Cuneiform's languages: its code, ISO 639-1 for the name (ruseng and
     *  auto have their own; a page in several languages, A+B, the names of
     *  each). auto: Cuneiform reads a strip of the page in its languages and
     *  keeps the one that reads best. */
    private static final String[][] LANGUAGES = {
        {"auto", ""}, {"eng", "en"}, {"ukr", "uk"}, {"rus", "ru"}, {"ruseng", ""},
        {"ukr+eng", "uk+en"}, {"ukr+rus", "uk+ru"}, {"bul+eng", "bg+en"}, {"srp+eng", "sr+en"},
        {"ger", "de"}, {"fra", "fr"},
        {"spa", "es"}, {"ita", "it"}, {"por", "pt"}, {"pol", "pl"}, {"cze", "cs"}, {"bul", "bg"},
        {"srp", "sr"}, {"hrv", "hr"}, {"slv", "sl"}, {"rum", "ro"}, {"hun", "hu"}, {"dut", "nl"},
        {"dan", "da"}, {"swe", "sv"}, {"lav", "lv"}, {"lit", "lt"}, {"est", "et"}, {"tur", "tr"},
    };
    /** Output formats: cuneiform -f name, file extension, MIME type. */
    private static final String[][] FORMATS = {
        {"text", "txt", "text/plain"},
        {"docx", "docx", "application/vnd.openxmlformats-officedocument.wordprocessingml.document"},
        {"pdf", "pdf", "application/pdf"},
        {"html", "html", "text/html"},
    };

    private final ExecutorService worker = Executors.newSingleThreadExecutor();
    private final Handler ui = new Handler(Looper.getMainLooper());
    private CuneiformRunner runner;
    private volatile String foundLanguage;	// what -l auto found, for the status

    private ImageView preview;
    private Button viewPage;
    private Spinner language, format;
    private CheckBox table;
    private Button recognize, share, save, copy;
    private ProgressBar progress;
    private TextView status, result;

    private List<File> pages = new ArrayList<>();
    private File output;	// the last result file
    private String outputMime;
    private boolean busy;

    @Override
    protected void onCreate(Bundle state) {
        super.onCreate(state);
        setContentView(R.layout.activity_main);
        runner = new CuneiformRunner(this);
        preview = findViewById(R.id.preview);
        viewPage = findViewById(R.id.view_page);
        language = findViewById(R.id.language);
        format = findViewById(R.id.format);
        table = findViewById(R.id.table);
        recognize = findViewById(R.id.recognize);
        share = findViewById(R.id.share);
        save = findViewById(R.id.save);
        copy = findViewById(R.id.copy);
        progress = findViewById(R.id.progress);
        status = findViewById(R.id.status);
        result = findViewById(R.id.result);

        List<String> names = new ArrayList<>();
        for (String[] l : LANGUAGES) names.add(languageName(l));
        language.setAdapter(adapter(names));
        format.setAdapter(adapter(Arrays.asList(getResources().getStringArray(R.array.formats))));
        SharedPreferences prefs = getPreferences(MODE_PRIVATE);
        language.setSelection(indexOf(prefs.getString("language", defaultLanguage())));
        format.setSelection(Math.min(prefs.getInt("format", 0), FORMATS.length - 1));
        table.setChecked(prefs.getBoolean("table", false));

        findViewById(R.id.pick).setOnClickListener(v -> pick());
        findViewById(R.id.camera).setOnClickListener(v -> camera());
        preview.setOnClickListener(v -> viewPages());
        viewPage.setOnClickListener(v -> viewPages());
        recognize.setOnClickListener(v -> { if (busy) runner.cancel(); else recognize(); });
        share.setOnClickListener(v -> share());
        save.setOnClickListener(v -> save());
        copy.setOnClickListener(v -> copy());

        if (state != null) {
            for (String p : state.getStringArrayList("pages") != null ? state.getStringArrayList("pages") : new ArrayList<String>())
                pages.add(new File(p));
            result.setText(state.getCharSequence("result"));
            String out = state.getString("output");
            if (out != null) { output = new File(out); outputMime = state.getString("mime"); }
            showPreview();
        } else {
            handleShare(getIntent());
        }
        updateButtons();
    }

    @Override
    protected void onNewIntent(Intent intent) {
        super.onNewIntent(intent);
        handleShare(intent);
    }

    @Override
    protected void onSaveInstanceState(Bundle state) {
        super.onSaveInstanceState(state);
        ArrayList<String> paths = new ArrayList<>();
        for (File p : pages) paths.add(p.getPath());
        state.putStringArrayList("pages", paths);
        state.putCharSequence("result", result.getText());
        if (output != null) { state.putString("output", output.getPath()); state.putString("mime", outputMime); }
    }

    @Override
    protected void onPause() {
        super.onPause();
        getPreferences(MODE_PRIVATE).edit()
            .putString("language", LANGUAGES[language.getSelectedItemPosition()][0])
            .putInt("format", format.getSelectedItemPosition())
            .putBoolean("table", table.isChecked())
            .apply();
    }

    @Override
    protected void onDestroy() {
        runner.cancel();
        worker.shutdownNow();
        super.onDestroy();
    }

    // ------------------------------------------------------------- input

    private void handleShare(Intent intent) {
        if (intent == null) return;
        Uri uri = null;
        if (Intent.ACTION_SEND.equals(intent.getAction())) uri = intent.getParcelableExtra(Intent.EXTRA_STREAM);
        else if (Intent.ACTION_VIEW.equals(intent.getAction())) uri = intent.getData();
        if (uri != null) load(uri);
    }

    private void pick() {
        Intent i = new Intent(Intent.ACTION_OPEN_DOCUMENT);
        i.addCategory(Intent.CATEGORY_OPENABLE);
        i.setType("*/*");
        i.putExtra(Intent.EXTRA_MIME_TYPES, new String[]{"image/*", "application/pdf"});
        startActivityForResult(i, PICK);
    }

    private void camera() {
        File photo = new File(cacheDir("camera"), "photo.jpg");
        Uri uri = FileProvider.getUriForFile(this, getPackageName() + ".files", photo);
        Intent i = new Intent(MediaStore.ACTION_IMAGE_CAPTURE);
        i.putExtra(MediaStore.EXTRA_OUTPUT, uri);
        i.addFlags(Intent.FLAG_GRANT_WRITE_URI_PERMISSION | Intent.FLAG_GRANT_READ_URI_PERMISSION);
        try {
            startActivityForResult(i, CAMERA);
        } catch (android.content.ActivityNotFoundException e) {
            toast(getString(R.string.no_camera));
        }
    }

    @Override
    protected void onActivityResult(int request, int code, Intent data) {
        super.onActivityResult(request, code, data);
        if (code != RESULT_OK) return;
        if (request == PICK && data != null && data.getData() != null) load(data.getData());
        else if (request == CAMERA) load(Uri.fromFile(new File(cacheDir("camera"), "photo.jpg")));
        else if (request == SAVE && data != null && data.getData() != null) saveTo(data.getData());
        else if (request == PAGE && data != null && data.getBooleanExtra(PageActivity.CHANGED, false)) pagesChanged();
    }

    private void load(Uri uri) {
        if (busy) return;
        setBusy(true, getString(R.string.opening));
        result.setText("");
        output = null;
        worker.execute(() -> {
            try {
                List<File> prepared = Pages.prepare(getContentResolver(), uri, cacheDir("pages"),
                    (done, total) -> ui.post(() -> status.setText(getString(R.string.preparing_page, done, total))));
                ui.post(() -> {
                    pages = prepared;
                    showPreview();
                    setBusy(false, getResources().getQuantityString(R.plurals.pages_ready, prepared.size(), prepared.size()));
                });
            } catch (IOException | RuntimeException | OutOfMemoryError e) {
                ui.post(() -> { pages = new ArrayList<>(); showPreview(); setBusy(false, getString(R.string.cannot_open, message(e))); });
            }
        });
    }

    private void showPreview() {
        if (pages.isEmpty() || !pages.get(0).isFile()) {
            preview.setImageDrawable(null);
            preview.setVisibility(View.GONE);
            viewPage.setVisibility(View.GONE);
            return;
        }
        Bitmap b = Pages.preview(pages.get(0), 1200);
        preview.setImageBitmap(b);
        preview.setVisibility(b != null ? View.VISIBLE : View.GONE);
        viewPage.setVisibility(b != null ? View.VISIBLE : View.GONE);
    }

    /** The pages to zoom into and crop. */
    private void viewPages() {
        if (busy || pages.isEmpty()) return;
        ArrayList<String> paths = new ArrayList<>();
        for (File p : pages) paths.add(p.getPath());
        startActivityForResult(new Intent(this, PageActivity.class).putStringArrayListExtra(PageActivity.PAGES, paths), PAGE);
    }

    /** A page cropped or restored: the result was of the pages as they were. */
    private void pagesChanged() {
        showPreview();
        if (output != null || result.length() > 0) {
            output = null;
            result.setText("");
            status.setText(R.string.cropped);
        }
        updateButtons();
    }

    // ------------------------------------------------------------- recognition

    private void recognize() {
        if (pages.isEmpty()) { toast(getString(R.string.choose_first)); return; }
        final String lang = LANGUAGES[language.getSelectedItemPosition()][0];
        final String[] fmt = FORMATS[format.getSelectedItemPosition()];
        final List<File> inputs = new ArrayList<>(pages);
        // the zones marked: "page kind left top width height" a line
        StringBuilder zoneLines = new StringBuilder();
        for (int i = 0; i < inputs.size(); i++)
            for (Pages.Zone z : Pages.zones(inputs.get(i)))
                zoneLines.append(i + 1).append(' ').append(z.kind).append(' ').append(z.left).append(' ')
                    .append(z.top).append(' ').append(z.width).append(' ').append(z.height).append('\n');
        final String zoneText = zoneLines.toString();
        // pages of zones are shown as text (their tables with tabs); --table is for the others
        final boolean asTable = table.isChecked() && zoneText.isEmpty();
        final boolean tableOthers = table.isChecked();
        foundLanguage = null;
        setBusy(true, getString(R.string.recognizing));
        worker.execute(() -> {
            try {
                File work = cacheDir("result");
                File[] old = work.listFiles();
                if (old != null) for (File f : old) deleteTree(f);
                File zones = null;
                if (!zoneText.isEmpty()) {
                    zones = new File(work, "zones.txt");
                    write(zones, zoneText);
                }
                // the text to show: a table is shown row by row
                File shown = new File(work, asTable ? "result.cells" : "result.txt");
                run(arguments(lang, asTable ? "cells" : "text", asTable || (zones != null && tableOthers), zones, shown, inputs), work);
                // (pages are apart by form feeds)
                String text = (asTable ? cellsAsText(read(shown)) : read(shown)).replace('\f', '\n');
                File file = shown;
                String mime = "text/plain";
                if (asTable && fmt[0].equals("text")) {
                    file = new File(work, "result.txt");
                    write(file, cellsAsTabs(read(shown)));
                } else if (!fmt[0].equals("text")) {
                    file = new File(work, "result." + fmt[1]);
                    // --table needs a format that has tables: not html
                    run(arguments(lang, fmt[0], tableOthers && (zones != null || !fmt[0].equals("html")), zones, file, inputs), work);
                    mime = fmt[2];
                }
                final File done = file;
                final String doneMime = mime;
                final String found = foundLanguage;
                ui.post(() -> {
                    result.setText(text.trim().isEmpty() ? getString(R.string.no_text) : text);
                    output = done;
                    outputMime = doneMime;
                    String message = getString(R.string.done, done.getName());
                    if (found != null) message += " · " + getString(R.string.found_language, found);
                    setBusy(false, message);
                });
            } catch (InterruptedException e) {
                ui.post(() -> setBusy(false, getString(R.string.stopped)));
            } catch (IOException | RuntimeException e) {
                ui.post(() -> setBusy(false, getString(R.string.failed, message(e))));
            }
        });
    }

    private static List<String> arguments(String lang, String fmt, boolean asTable, File zones, File out, List<File> inputs) {
        List<String> a = new ArrayList<>(Arrays.asList("-l", lang, "-f", fmt, "-o", out.getPath()));
        if (asTable) a.add("--table");
        if (zones != null) { a.add("--zones"); a.add(zones.getPath()); }
        for (File f : inputs) a.add(f.getPath());
        return a;
    }

    private void run(List<String> args, File work) throws IOException, InterruptedException {
        CuneiformRunner.Result r = runner.run(args, work, line -> {
            String l = line.trim();
            if (l.startsWith("Page ")) ui.post(() -> status.setText(getString(R.string.recognizing) + " " + l));
            // -l auto: "Language rus (Russian, found by reading; -l gives it)."
            if (l.startsWith("Language ") && l.contains("found by reading")) {
                String code = l.substring(9).split(" ", 2)[0];
                int at = indexOf(code);
                if (LANGUAGES[at][0].equals(code)) foundLanguage = languageName(LANGUAGES[at]);
            }
        });
        if (r.exitCode != 0) {
            String out = r.output.trim();
            int cut = out.lastIndexOf('\n');
            throw new IOException(out.isEmpty() ? "cuneiform: " + r.exitCode : cut >= 0 ? out.substring(cut + 1) : out);
        }
    }

    /** -f cells to rows of cells apart by " | " (a blank line between tables). */
    static String cellsAsText(String cells) { return cellRows(cells, " | ", "\n"); }

    /** -f cells to tab-separated rows, as spreadsheets paste them. */
    static String cellsAsTabs(String cells) { return cellRows(cells, "\t", " "); }

    private static String cellRows(String cells, String between, String newline) {
        TreeMap<Long, TreeMap<Integer, TreeMap<Integer, String>>> tables = new TreeMap<>();
        String[] lines = cells.split("\n");
        for (int i = 1; i < lines.length; i++) {
            String[] f = lines[i].split("\t", -1);
            if (f.length != 11) continue;
            try {
                long key = Long.parseLong(f[0]) * 100000 + Long.parseLong(f[1]);
                tables.computeIfAbsent(key, k -> new TreeMap<>())
                    .computeIfAbsent(Integer.parseInt(f[2]), k -> new TreeMap<>())
                    .put(Integer.parseInt(f[3]), unescape(f[10], newline));
            } catch (NumberFormatException ignored) {
                // not a cell
            }
        }
        StringBuilder s = new StringBuilder();
        for (TreeMap<Integer, TreeMap<Integer, String>> t : tables.values()) {
            if (s.length() > 0) s.append('\n');
            for (TreeMap<Integer, String> row : t.values())
                s.append(String.join(between, row.values())).append('\n');
        }
        return s.toString();
    }

    private static String unescape(String s, String newline) {
        StringBuilder o = new StringBuilder();
        for (int i = 0; i < s.length(); i++) {
            char c = s.charAt(i);
            if (c == '\\' && i + 1 < s.length()) {
                char e = s.charAt(++i);
                o.append(e == 'n' ? newline : e == 't' ? " " : String.valueOf(e));
            } else o.append(c);
        }
        return o.toString();
    }

    // ------------------------------------------------------------- result

    private void share() {
        if (output == null || !output.isFile()) return;
        Uri uri = FileProvider.getUriForFile(this, getPackageName() + ".files", output);
        Intent i = new Intent(Intent.ACTION_SEND);
        i.setType(outputMime);
        i.putExtra(Intent.EXTRA_STREAM, uri);
        if (outputMime.equals("text/plain")) i.putExtra(Intent.EXTRA_TEXT, result.getText().toString());
        i.setClipData(ClipData.newRawUri("", uri));
        i.addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION);
        startActivity(Intent.createChooser(i, getString(R.string.share)));
    }

    private void save() {
        if (output == null || !output.isFile()) return;
        Intent i = new Intent(Intent.ACTION_CREATE_DOCUMENT);
        i.addCategory(Intent.CATEGORY_OPENABLE);
        i.setType(outputMime);
        String ext = output.getName().substring(output.getName().lastIndexOf('.'));
        i.putExtra(Intent.EXTRA_TITLE, "cuneiform" + ext);
        startActivityForResult(i, SAVE);
    }

    private void saveTo(Uri uri) {
        final File from = output;
        worker.execute(() -> {
            try (InputStream in = new FileInputStream(from); OutputStream out = getContentResolver().openOutputStream(uri)) {
                if (out == null) throw new IOException("cannot write there");
                byte[] b = new byte[1 << 16];
                for (int n; (n = in.read(b)) > 0; ) out.write(b, 0, n);
                ui.post(() -> toast(getString(R.string.saved)));
            } catch (IOException e) {
                ui.post(() -> toast(getString(R.string.failed, message(e))));
            }
        });
    }

    private void copy() {
        ClipboardManager clip = (ClipboardManager) getSystemService(Context.CLIPBOARD_SERVICE);
        clip.setPrimaryClip(ClipData.newPlainText("Cuneiform", result.getText()));
        toast(getString(R.string.copied));
    }

    // ------------------------------------------------------------- helpers

    private void setBusy(boolean b, String message) {
        busy = b;
        progress.setVisibility(b ? View.VISIBLE : View.GONE);
        status.setText(message);
        updateButtons();
    }

    private void updateButtons() {
        recognize.setText(busy ? R.string.stop : R.string.recognize);
        recognize.setEnabled(busy || !pages.isEmpty());
        findViewById(R.id.pick).setEnabled(!busy);
        findViewById(R.id.camera).setEnabled(!busy);
        viewPage.setEnabled(!busy);
        boolean have = !busy && output != null && output.isFile();
        share.setEnabled(have);
        save.setEnabled(have);
        copy.setEnabled(!busy && result.length() > 0);
    }

    private ArrayAdapter<String> adapter(List<String> items) {
        ArrayAdapter<String> a = new ArrayAdapter<>(this, android.R.layout.simple_spinner_item, items);
        a.setDropDownViewResource(android.R.layout.simple_spinner_dropdown_item);
        return a;
    }

    private String languageName(String[] l) {
        if (l[0].equals("auto")) return getString(R.string.automatic);
        if (l[1].isEmpty()) return getString(R.string.russian_english);
        StringBuilder names = new StringBuilder();
        for (String code : l[1].split("\\+")) {
            String name = new Locale(code).getDisplayLanguage();
            if (name.isEmpty()) return l[0];
            if (names.length() > 0) names.append(" + ");
            names.append(Character.toUpperCase(name.charAt(0))).append(name.substring(1));
        }
        return names.toString();
    }

    private static String defaultLanguage() {
        return "auto";
    }

    private static int indexOf(String code) {
        for (int i = 0; i < LANGUAGES.length; i++) if (LANGUAGES[i][0].equals(code)) return i;
        return 0;
    }

    private File cacheDir(String name) {
        File d = new File(getCacheDir(), name);
        d.mkdirs();
        return d;
    }

    private static void deleteTree(File f) {
        File[] in = f.listFiles();
        if (in != null) for (File c : in) deleteTree(c);
        f.delete();
    }

    private static String read(File f) throws IOException {
        try (InputStream in = new FileInputStream(f)) {
            java.io.ByteArrayOutputStream b = new java.io.ByteArrayOutputStream();
            byte[] buf = new byte[1 << 16];
            for (int n; (n = in.read(buf)) > 0; ) b.write(buf, 0, n);
            return b.toString(StandardCharsets.UTF_8.name());
        }
    }

    private static void write(File f, String s) throws IOException {
        try (OutputStream out = new java.io.FileOutputStream(f)) { out.write(s.getBytes(StandardCharsets.UTF_8)); }
    }

    private static String message(Throwable e) {
        return e.getMessage() != null ? e.getMessage() : e.getClass().getSimpleName();
    }

    private void toast(String s) { Toast.makeText(this, s, Toast.LENGTH_SHORT).show(); }
}
