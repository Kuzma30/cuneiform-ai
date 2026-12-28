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
import java.util.List;
import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;

/**
 * The prepared pages one by one, to zoom into, to crop and to mark the parts
 * to read. Cropping shows what the page was made from (a photo as taken, a
 * PDF page as drawn) with a frame of four corners: the photo's page is cut
 * out by them, squared and prepared again; "Restore" goes back to the page
 * as first prepared. Zones are marked on the prepared page, each text, a
 * table or a picture, and are read in their order (cuneiform --zones). The
 * result says whether any page was changed.
 */
public class PageActivity extends Activity {
    static final String PAGES = "pages", INDEX = "index", CHANGED = "changed";
    private static final int ZOOM_SIDE = 4096;	// the most pixels of a page to zoom into
    static final String[] KINDS = {"text", "table", "picture"};	// as cuneiform --zones names them

    private final ExecutorService worker = Executors.newSingleThreadExecutor();
    private final Handler ui = new Handler(Looper.getMainLooper());
    private final ArrayList<File> pages = new ArrayList<>();
    private int index;
    private boolean changed;
    private int chosenKind = PageView.TEXT;	// of the next zone drawn
    private int[] shownSize;	// the pixels of the picture shown: the page, or what it is cropped from
    private Bitmap pageBitmap;	// the prepared page, kept while cropping shows the other

    private PageView view;
    private TextView counter, hint;
    private Button previous, next, crop, zonesButton, restore, apply;
    private Button[] kinds;
    private View viewBar, cropBar, zonesBar;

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
        zonesButton = findViewById(R.id.zones);
        restore = findViewById(R.id.restore);
        apply = findViewById(R.id.crop_apply);
        viewBar = findViewById(R.id.view_bar);
        cropBar = findViewById(R.id.crop_bar);
        zonesBar = findViewById(R.id.zones_bar);
        kinds = new Button[]{findViewById(R.id.kind_text), findViewById(R.id.kind_table), findViewById(R.id.kind_picture)};
        view.setKindNames(new String[]{getString(R.string.kind_text), getString(R.string.kind_table), getString(R.string.kind_picture)});
        view.setListener(new PageView.Listener() {
            @Override public void zonesChanged() { saveZones(); updateBar(); }
            @Override public void selected(int zone) {
                if (zone >= 0) chosenKind = view.getZones().get(zone).kind;
                updateBar();
            }
        });

        previous.setOnClickListener(v -> show(index - 1));
        next.setOnClickListener(v -> show(index + 1));
        crop.setOnClickListener(v -> startCrop());
        zonesButton.setOnClickListener(v -> setMode(PageView.ZONES));
        restore.setOnClickListener(v -> restore());
        findViewById(R.id.crop_cancel).setOnClickListener(v -> endCrop());
        apply.setOnClickListener(v -> applyCrop());
        for (int k = 0; k < kinds.length; k++) {
            final int kind = k;
            kinds[k].setOnClickListener(v -> { chosenKind = kind; view.setKind(kind); updateBar(); });
        }
        findViewById(R.id.zone_add).setOnClickListener(v -> { view.add(kindNow()); updateBar(); });
        findViewById(R.id.zone_remove).setOnClickListener(v -> view.removeSelected());
        findViewById(R.id.zones_done).setOnClickListener(v -> setMode(PageView.VIEW));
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
        if (view.getMode() == PageView.CROP) endCrop();
        else if (view.getMode() == PageView.ZONES) setMode(PageView.VIEW);
        else super.onBackPressed();
    }

    @Override
    protected void onDestroy() {
        worker.shutdownNow();
        super.onDestroy();
    }

    // ------------------------------------------------------------- pages

    private void show(int at) {
        if (at < 0 || at >= pages.size()) return;
        index = at;
        setMode(PageView.VIEW);
        load(pages.get(at), true);
    }

    /** Shows 'file' (the page, or what it is cropped from); then, for the page, its zones. */
    private void load(File file, boolean isPage) {
        final int at = index;
        setEnabled(false);
        worker.execute(() -> {
            Bitmap b = null;
            int[] size = null;
            try {
                size = Pages.size(file);
                b = Pages.full(file, ZOOM_SIDE);
            } catch (IOException | RuntimeException | OutOfMemoryError ignored) {
                // shown as nothing
            }
            final Bitmap shown = b;
            final int[] sizeShown = size;
            ui.post(() -> {
                if (isDestroyed() || at != index) { if (shown != null) shown.recycle(); return; }
                Bitmap old = view.getBitmap();
                view.setBitmap(shown);
                shownSize = sizeShown;
                if (isPage) {
                    if (old != null && old != shown && old != pageBitmap) old.recycle();
                    if (pageBitmap != null && pageBitmap != shown) pageBitmap.recycle();
                    pageBitmap = shown;
                    view.setZones(zonesOf(pages.get(index)));
                } else {
                    float[] q = toShown(Pages.corners(pages.get(index)));
                    view.setQuad(q);
                }
                setEnabled(true);
            });
        });
    }

    private void setMode(int mode) {
        view.setMode(mode);
        viewBar.setVisibility(mode == PageView.VIEW ? View.VISIBLE : View.GONE);
        cropBar.setVisibility(mode == PageView.CROP ? View.VISIBLE : View.GONE);
        zonesBar.setVisibility(mode == PageView.ZONES ? View.VISIBLE : View.GONE);
        updateBar();
    }

    // ------------------------------------------------------------- crop

    /** Cropping shows what the page was made from, the frame where it was cut. */
    private void startCrop() {
        setMode(PageView.CROP);
        File from = Pages.uncropped(pages.get(index));
        if (!from.equals(pages.get(index))) load(from, false);
        else view.setQuad(toShown(Pages.corners(pages.get(index))));
    }

    private void endCrop() {
        setMode(PageView.VIEW);
        if (view.getBitmap() != pageBitmap) {
            Bitmap other = view.getBitmap();
            view.setBitmap(pageBitmap);
            if (other != null) other.recycle();
            view.setZones(zonesOf(pages.get(index)));
            try { shownSize = Pages.size(pages.get(index)); } catch (IOException e) { shownSize = null; }
        }
    }

    /** Corners in the pixels of the file to those of the bitmap shown (null: the whole). */
    private float[] toShown(double[] q) {
        Bitmap b = view.getBitmap();
        if (q == null || b == null || shownSize == null) return null;
        float sx = (float) b.getWidth() / shownSize[0], sy = (float) b.getHeight() / shownSize[1];
        float[] out = new float[8];
        for (int i = 0; i < 8; i++) out[i] = (float) q[i] * (i % 2 == 0 ? sx : sy);
        return out;
    }

    private void applyCrop() {
        Bitmap b = view.getBitmap();
        if (b == null || shownSize == null) return;
        float[] f = view.getQuad();
        double sx = (double) shownSize[0] / b.getWidth(), sy = (double) shownSize[1] / b.getHeight();
        final double[] q = new double[8];
        for (int i = 0; i < 8; i++) {
            q[i] = f[i] * (i % 2 == 0 ? sx : sy);
            // within a pixel of the edge: on it
            double edge = i % 2 == 0 ? shownSize[0] : shownSize[1];
            if (q[i] < 1) q[i] = 0;
            if (q[i] > edge - 1) q[i] = edge;
        }
        final File page = pages.get(index);
        setEnabled(false);
        hint.setText(R.string.preparing);
        worker.execute(() -> {
            try {
                Pages.cropTo(page, q);
                ui.post(this::pageChanged);
            } catch (IOException | RuntimeException | OutOfMemoryError e) {
                ui.post(() -> { setEnabled(true); updateBar(); failed(e); });
            }
        });
    }

    private void restore() {
        final File page = pages.get(index);
        setEnabled(false);
        hint.setText(R.string.preparing);
        worker.execute(() -> {
            try {
                Pages.restore(page);
                ui.post(this::pageChanged);
            } catch (IOException | RuntimeException | OutOfMemoryError e) {
                ui.post(() -> { setEnabled(true); updateBar(); failed(e); });
            }
        });
    }

    private void pageChanged() {
        markChanged();
        show(index);
    }

    private void markChanged() {
        changed = true;
        setResult(RESULT_OK, getIntent().putExtra(CHANGED, true));
    }

    // ------------------------------------------------------------- zones

    /** The page's zones, in the pixels of the bitmap shown. */
    private List<PageView.Zone> zonesOf(File page) {
        List<PageView.Zone> out = new ArrayList<>();
        Bitmap b = view.getBitmap();
        if (b == null || shownSize == null) return out;
        float sx = (float) b.getWidth() / shownSize[0], sy = (float) b.getHeight() / shownSize[1];
        for (Pages.Zone z : Pages.zones(page)) {
            int kind = java.util.Arrays.asList(KINDS).indexOf(z.kind);
            if (kind < 0) continue;
            out.add(new PageView.Zone(kind, new RectF(z.left * sx, z.top * sy, (z.left + z.width) * sx, (z.top + z.height) * sy)));
        }
        return out;
    }

    private void saveZones() {
        Bitmap b = view.getBitmap();
        if (b == null || shownSize == null) return;
        float sx = (float) shownSize[0] / b.getWidth(), sy = (float) shownSize[1] / b.getHeight();
        List<Pages.Zone> out = new ArrayList<>();
        for (PageView.Zone z : view.getZones()) {
            int left = Math.round(z.rect.left * sx), top = Math.round(z.rect.top * sy);
            out.add(new Pages.Zone(KINDS[z.kind], left, top,
                Math.max(1, Math.round(z.rect.right * sx) - left), Math.max(1, Math.round(z.rect.bottom * sy) - top)));
        }
        try {
            Pages.saveZones(pages.get(index), out);
            markChanged();
        } catch (IOException e) {
            failed(e);
        }
    }

    /** The kind the next zone gets: the selected one's, else the last chosen. */
    private int kindNow() {
        int s = view.getSelected();
        return s >= 0 ? view.getZones().get(s).kind : chosenKind;
    }

    // ------------------------------------------------------------- bars

    private void failed(Throwable e) {
        String m = e.getMessage() != null ? e.getMessage() : e.getClass().getSimpleName();
        Toast.makeText(this, getString(R.string.failed, m), Toast.LENGTH_SHORT).show();
    }

    private void setEnabled(boolean on) {
        for (View v : new View[]{previous, next, crop, zonesButton, restore, apply}) v.setEnabled(on);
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
        File page = pages.get(index);
        restore.setEnabled(Pages.isCropped(page));
        int n = view.getZones().size();
        zonesButton.setText(n > 0 ? getString(R.string.zones_count, n) : getString(R.string.zones));
        int mode = view.getMode();
        if (mode == PageView.CROP) hint.setText(Pages.isPhoto(page) ? R.string.crop_hint_photo : R.string.crop_hint);
        else if (mode == PageView.ZONES) {
            hint.setText(view.isAdding() ? R.string.zones_add_hint : n == 0 ? R.string.zones_hint : R.string.zones_edit_hint);
            int selected = view.getSelected();
            int kind = selected >= 0 ? view.getZones().get(selected).kind : kindNow();
            for (int k = 0; k < kinds.length; k++) {
                kinds[k].setSelected(k == kind);
                kinds[k].setAlpha(k == kind ? 1f : 0.5f);
            }
            findViewById(R.id.zone_remove).setEnabled(selected >= 0);
        } else hint.setText(n > 0 ? R.string.zoom_hint_zones : R.string.zoom_hint);
    }
}
