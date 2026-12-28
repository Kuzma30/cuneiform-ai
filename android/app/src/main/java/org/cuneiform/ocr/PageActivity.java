package org.cuneiform.ocr;

import android.app.Activity;
import android.graphics.Bitmap;
import android.graphics.RectF;
import android.os.Bundle;
import android.os.Handler;
import android.os.Looper;
import android.view.View;
import android.widget.Button;
import android.widget.TextView;
import android.widget.Toast;

import java.io.File;
import java.io.IOException;
import java.util.ArrayList;
import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;

/**
 * The prepared pages one by one, to zoom into and to crop: what is cut off
 * is not read. A cropped page can be restored as it was prepared. The
 * result says whether any page was changed.
 */
public class PageActivity extends Activity {
    static final String PAGES = "pages", INDEX = "index", CHANGED = "changed";
    private static final int ZOOM_SIDE = 4096;	// the most pixels of a page to zoom into

    private final ExecutorService worker = Executors.newSingleThreadExecutor();
    private final Handler ui = new Handler(Looper.getMainLooper());
    private final ArrayList<File> pages = new ArrayList<>();
    private int index;
    private boolean changed;
    private int[] pageSize;	// the shown page's pixels: width, height

    private PageView view;
    private TextView counter, hint;
    private Button previous, next, crop, restore;
    private View viewBar, cropBar;

    @Override
    protected void onCreate(Bundle state) {
        super.onCreate(state);
        setContentView(R.layout.activity_page);
        ArrayList<String> paths = getIntent().getStringArrayListExtra(PAGES);
        if (paths != null) for (String p : paths) pages.add(new File(p));
        if (pages.isEmpty()) { finish(); return; }
        index = state != null ? state.getInt(INDEX) : getIntent().getIntExtra(INDEX, 0);
        index = Math.max(0, Math.min(index, pages.size() - 1));
        changed = state != null && state.getBoolean(CHANGED);
        if (changed) setResult(RESULT_OK, getIntent().putExtra(CHANGED, true));

        view = findViewById(R.id.page);
        counter = findViewById(R.id.counter);
        hint = findViewById(R.id.page_hint);
        previous = findViewById(R.id.previous);
        next = findViewById(R.id.next);
        crop = findViewById(R.id.crop);
        restore = findViewById(R.id.restore);
        viewBar = findViewById(R.id.view_bar);
        cropBar = findViewById(R.id.crop_bar);

        previous.setOnClickListener(v -> show(index - 1));
        next.setOnClickListener(v -> show(index + 1));
        crop.setOnClickListener(v -> setCropping(true));
        restore.setOnClickListener(v -> restore());
        findViewById(R.id.crop_cancel).setOnClickListener(v -> setCropping(false));
        findViewById(R.id.crop_apply).setOnClickListener(v -> applyCrop());
        show(index);
    }

    @Override
    protected void onSaveInstanceState(Bundle state) {
        super.onSaveInstanceState(state);
        state.putInt(INDEX, index);
        state.putBoolean(CHANGED, changed);
    }

    @Override
    public void onBackPressed() {
        if (view.isCropping()) setCropping(false);
        else super.onBackPressed();
    }

    @Override
    protected void onDestroy() {
        worker.shutdownNow();
        super.onDestroy();
    }

    private void show(int at) {
        if (at < 0 || at >= pages.size()) return;
        index = at;
        setCropping(false);
        final File page = pages.get(at);
        setEnabled(false);
        worker.execute(() -> {
            Bitmap b = null;
            int[] size = null;
            try {
                size = Pages.size(page);
                b = Pages.full(page, ZOOM_SIDE);
            } catch (IOException | RuntimeException | OutOfMemoryError ignored) {
                // shown as nothing
            }
            final Bitmap shown = b;
            final int[] shownSize = size;
            ui.post(() -> {
                if (isDestroyed() || at != index) { if (shown != null) shown.recycle(); return; }
                Bitmap old = view.getBitmap();
                view.setBitmap(shown);
                if (old != null && old != shown) old.recycle();
                pageSize = shownSize;
                setEnabled(true);
            });
        });
    }

    private void setCropping(boolean on) {
        view.setCropping(on);
        viewBar.setVisibility(on ? View.GONE : View.VISIBLE);
        cropBar.setVisibility(on ? View.VISIBLE : View.GONE);
        updateBar();
    }

    private void applyCrop() {
        Bitmap b = view.getBitmap();
        if (b == null || pageSize == null) return;
        RectF r = view.getCrop();
        float sx = (float) pageSize[0] / b.getWidth(), sy = (float) pageSize[1] / b.getHeight();
        final int x = Math.round(r.left * sx), y = Math.round(r.top * sy);
        final int w = Math.round(r.right * sx) - x, h = Math.round(r.bottom * sy) - y;
        if (x <= 0 && y <= 0 && w >= pageSize[0] && h >= pageSize[1]) { setCropping(false); return; }
        final File page = pages.get(index);
        setEnabled(false);
        worker.execute(() -> {
            try {
                Pages.crop(page, x, y, w, h);
                ui.post(this::pageChanged);
            } catch (IOException | RuntimeException | OutOfMemoryError e) {
                ui.post(() -> { setEnabled(true); failed(e); });
            }
        });
    }

    private void restore() {
        final File page = pages.get(index);
        setEnabled(false);
        worker.execute(() -> {
            try {
                Pages.restore(page);
                ui.post(this::pageChanged);
            } catch (IOException | RuntimeException e) {
                ui.post(() -> { setEnabled(true); failed(e); });
            }
        });
    }

    private void pageChanged() {
        changed = true;
        setResult(RESULT_OK, getIntent().putExtra(CHANGED, true));
        show(index);
    }

    private void failed(Throwable e) {
        String m = e.getMessage() != null ? e.getMessage() : e.getClass().getSimpleName();
        Toast.makeText(this, getString(R.string.failed, m), Toast.LENGTH_SHORT).show();
    }

    private void setEnabled(boolean on) {
        for (View v : new View[]{previous, next, crop, restore, findViewById(R.id.crop_apply)}) v.setEnabled(on);
        if (on) updateBar();
    }

    private void updateBar() {
        boolean several = pages.size() > 1;
        previous.setVisibility(several ? View.VISIBLE : View.GONE);
        next.setVisibility(several ? View.VISIBLE : View.GONE);
        counter.setVisibility(several ? View.VISIBLE : View.GONE);
        counter.setText((index + 1) + " / " + pages.size());
        previous.setEnabled(index > 0);
        next.setEnabled(index < pages.size() - 1);
        restore.setEnabled(Pages.isCropped(pages.get(index)));
        hint.setText(view.isCropping() ? R.string.crop_hint : R.string.zoom_hint);
    }
}
