package org.cuneiform.ocr;

import android.content.Context;
import android.content.pm.PackageInfo;
import android.content.pm.PackageManager;
import android.content.res.AssetManager;

import java.io.BufferedReader;
import java.io.File;
import java.io.FileOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.io.InputStreamReader;
import java.io.OutputStream;
import java.nio.charset.StandardCharsets;
import java.util.ArrayList;
import java.util.List;
import java.util.Map;
import java.util.concurrent.TimeUnit;

/**
 * Runs Cuneiform's command line program, which the APK installs as
 * lib/<abi>/libcuneiform_exe.so next to the libraries it needs, with the
 * recognizer's data files copied out of the assets on first use.
 */
final class CuneiformRunner {
    interface Progress { void line(String text); }

    static final class Result {
        final int exitCode;
        final String output;
        Result(int exitCode, String output) { this.exitCode = exitCode; this.output = output; }
    }

    private final Context context;
    private volatile Process process;
    private volatile boolean cancelled;

    CuneiformRunner(Context context) { this.context = context.getApplicationContext(); }

    /** The data folder, filled from assets/cfdata when the app is new or updated. */
    File dataDir() throws IOException {
        File dir = new File(context.getFilesDir(), "cfdata");
        File stamp = new File(dir, ".version");
        String version = appVersion();
        if (stamp.isFile() && version.equals(readSmall(stamp))) return dir;
        AssetManager assets = context.getAssets();
        List<String> names = new ArrayList<>();
        try (BufferedReader r = new BufferedReader(new InputStreamReader(assets.open("cfdata/files.txt"), StandardCharsets.UTF_8))) {
            for (String line; (line = r.readLine()) != null; )
                if (!line.trim().isEmpty()) names.add(line.trim());
        }
        if (!dir.isDirectory() && !dir.mkdirs()) throw new IOException("cannot create " + dir);
        byte[] buffer = new byte[1 << 16];
        for (String name : names) {
            File to = new File(dir, name);
            File part = new File(dir, name + ".part");
            File folder = to.getParentFile();    // words/ for the word lists
            if (!folder.isDirectory() && !folder.mkdirs()) throw new IOException("cannot create " + folder);
            try (InputStream in = assets.open("cfdata/" + name); OutputStream out = new FileOutputStream(part)) {
                for (int n; (n = in.read(buffer)) > 0; ) out.write(buffer, 0, n);
            }
            if (!part.renameTo(to)) throw new IOException("cannot write " + to);
        }
        try (OutputStream out = new FileOutputStream(stamp)) { out.write(version.getBytes(StandardCharsets.UTF_8)); }
        return dir;
    }

    /** Runs cuneiform with the arguments in the folder 'work'; its output lines go to progress. */
    Result run(List<String> arguments, File work, Progress progress) throws IOException, InterruptedException {
        cancelled = false;
        File dataDir = dataDir();
        String libs = context.getApplicationInfo().nativeLibraryDir;
        List<String> command = new ArrayList<>();
        command.add(new File(libs, "libcuneiform_exe.so").getPath());
        command.addAll(arguments);
        ProcessBuilder builder = new ProcessBuilder(command).directory(work).redirectErrorStream(true);
        Map<String, String> env = builder.environment();
        env.put("LD_LIBRARY_PATH", libs);
        env.put("CF_DATADIR", dataDir.getPath());
        env.put("TMPDIR", context.getCacheDir().getPath());
        removeLeftovers(context.getCacheDir());
        Process p = builder.start();
        process = p;
        StringBuilder output = new StringBuilder();
        try (BufferedReader r = new BufferedReader(new InputStreamReader(p.getInputStream(), StandardCharsets.UTF_8))) {
            for (String line; (line = r.readLine()) != null; ) {
                output.append(line).append('\n');
                if (progress != null) progress.line(line);
            }
        }
        if (!p.waitFor(10, TimeUnit.MINUTES)) p.destroy();
        process = null;
        if (cancelled) throw new InterruptedException("cancelled");
        return new Result(p.exitValue(), output.toString());
    }

    /** Temporary folders of runs that were killed (one run at a time: none is in use). */
    private static void removeLeftovers(File cache) {
        File[] items = cache.listFiles();
        if (items == null) return;
        for (File f : items)
            if (f.isDirectory() && f.getName().startsWith("cuneiform-")) removeTree(f);
    }

    private static void removeTree(File f) {
        File[] in = f.listFiles();
        if (in != null) for (File c : in) removeTree(c);
        f.delete();
    }

    void cancel() {
        cancelled = true;
        Process p = process;
        if (p != null) p.destroy();
    }

    private String appVersion() {
        try {
            PackageInfo info = context.getPackageManager().getPackageInfo(context.getPackageName(), 0);
            return info.versionName + "/" + info.lastUpdateTime;
        } catch (PackageManager.NameNotFoundException e) {
            return "?";
        }
    }

    private static String readSmall(File f) {
        try (InputStream in = new java.io.FileInputStream(f)) {
            byte[] b = new byte[256];
            int n = in.read(b);
            return n > 0 ? new String(b, 0, n, StandardCharsets.UTF_8) : "";
        } catch (IOException e) {
            return "";
        }
    }
}
