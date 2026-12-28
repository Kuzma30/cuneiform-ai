package org.cuneiform.ocr;

import android.content.Context;
import android.graphics.Bitmap;
import android.graphics.Canvas;
import android.graphics.Color;
import android.graphics.Matrix;
import android.graphics.Paint;
import android.graphics.Path;
import android.graphics.RectF;
import android.util.AttributeSet;
import android.view.GestureDetector;
import android.view.MotionEvent;
import android.view.ScaleGestureDetector;
import android.view.View;

import java.util.ArrayList;
import java.util.List;

/**
 * A page to look at closely: two fingers zoom it, one moves it, a double tap
 * zooms in where it is tapped (and out again). Zooming works in every mode.
 *
 * CROP: a frame of four corners over the page, each dragged by itself (a
 * photo's page seen at an angle is a quadrilateral), or a side's two corners
 * at once by the side's middle; outside it the page is dimmed.
 *
 * ZONES: the parts of the page to read, each a rectangle of a kind (text,
 * table, picture), numbered in the order they are read. A tap selects one;
 * the selected one is moved by dragging it and sized by its sides and
 * corners; after add() the next drag draws a new one.
 */
public class PageView extends View {
    static final int VIEW = 0, CROP = 1, ZONES = 2;
    static final int TEXT = 0, TABLE = 1, PICTURE = 2;
    private static final int[] COLOURS = {0xFF1E88E5, 0xFF43A047, 0xFFFB8C00};
    private static final float MAX_ZOOM = 10f;	// over the page fitted on the screen
    private static final int LEFT = 1, TOP = 2, RIGHT = 4, BOTTOM = 8;
    private static final int NONE = 0, CORNER = 1, SIDE = 2, RESIZE = 3, MOVE = 4, DRAW = 5;

    /** Told when the zones change and when another one is selected. */
    interface Listener {
        void zonesChanged();
        void selected(int zone);
    }

    static final class Zone {
        int kind;
        final RectF rect;	// in the bitmap's pixels
        Zone(int kind, RectF rect) { this.kind = kind; this.rect = rect; }
    }

    private Bitmap bitmap;
    private final Matrix matrix = new Matrix();	// bitmap to view
    private final Matrix inverse = new Matrix();
    private float fitScale = 1f;
    private int mode = VIEW;
    private final float[] quad = new float[8];	// CROP: top left, top right, bottom right, bottom left
    private final List<Zone> zones = new ArrayList<>();
    private int selected = -1;
    private boolean adding;
    private int newKind = TEXT;
    private String[] kindNames = {"Text", "Table", "Picture"};
    private Listener listener;

    // the finger's grip: what it holds (NONE: the page, to move or zoom)
    private int grip = NONE, gripWhich;
    private float lastX, lastY, startX, startY;	// in the bitmap's pixels

    private final float density;
    private final Paint image = new Paint(Paint.FILTER_BITMAP_FLAG);
    private final Paint dim = new Paint();
    private final Paint line = new Paint(Paint.ANTI_ALIAS_FLAG);
    private final Paint fill = new Paint();
    private final Paint handle = new Paint(Paint.ANTI_ALIAS_FLAG);
    private final Paint label = new Paint(Paint.ANTI_ALIAS_FLAG);
    private final ScaleGestureDetector scaler;
    private final GestureDetector gestures;
    private final float[] point = new float[2];
    private final RectF mapped = new RectF();
    private final Path path = new Path();

    public PageView(Context context) { this(context, null); }

    public PageView(Context context, AttributeSet attrs) {
        super(context, attrs);
        density = context.getResources().getDisplayMetrics().density;
        dim.setColor(0x99000000);
        line.setStyle(Paint.Style.STROKE);
        line.setStrokeWidth(2 * density);
        handle.setColor(0xFF00897B);
        label.setTextSize(13 * density);
        label.setColor(Color.WHITE);
        scaler = new ScaleGestureDetector(context, new ScaleGestureDetector.SimpleOnScaleGestureListener() {
            @Override
            public boolean onScale(ScaleGestureDetector d) {
                zoomBy(d.getScaleFactor(), d.getFocusX(), d.getFocusY());
                return true;
            }
        });
        gestures = new GestureDetector(context, new GestureDetector.SimpleOnGestureListener() {
            @Override
            public boolean onDown(MotionEvent e) { return true; }

            @Override
            public boolean onScroll(MotionEvent e1, MotionEvent e2, float dx, float dy) {
                matrix.postTranslate(-dx, -dy);
                keepInView();
                return true;
            }

            @Override
            public boolean onSingleTapConfirmed(MotionEvent e) {
                if (mode == ZONES) select(zoneAt(e.getX(), e.getY()));
                return true;
            }

            @Override
            public boolean onDoubleTap(MotionEvent e) {
                if (scale() > fitScale * 1.2f) fit();
                else zoomBy(3f, e.getX(), e.getY());
                return true;
            }
        });
        setBackgroundColor(0xFF303030);
    }

    void setListener(Listener l) { listener = l; }

    void setKindNames(String[] names) { kindNames = names; invalidate(); }

    /** Shows 'b' fitted on the view (the frame round all of it). */
    void setBitmap(Bitmap b) {
        bitmap = b;
        if (b != null) setQuad(null);
        fit();
    }

    Bitmap getBitmap() { return bitmap; }

    void setMode(int m) {
        mode = m;
        grip = NONE;
        adding = false;
        if (m != ZONES) selected = -1;
        fit();
    }

    int getMode() { return mode; }

    // ------------------------------------------------------------- crop

    /** The frame's corners in the bitmap's pixels; null: round the whole bitmap. */
    void setQuad(float[] q) {
        if (bitmap == null) return;
        float w = bitmap.getWidth(), h = bitmap.getHeight();
        if (q == null) q = new float[]{0, 0, w, 0, w, h, 0, h};
        for (int i = 0; i < 8; i++) quad[i] = Math.max(0, Math.min(i % 2 == 0 ? w : h, q[i]));
        invalidate();
    }

    float[] getQuad() { return quad.clone(); }

    // ------------------------------------------------------------- zones

    List<Zone> getZones() { return zones; }

    void setZones(List<Zone> z) {
        zones.clear();
        zones.addAll(z);
        selected = -1;
        invalidate();
    }

    int getSelected() { return selected; }

    /** The next drag draws a zone of this kind. */
    void add(int kind) {
        newKind = kind;
        adding = true;
        select(-1);
    }

    boolean isAdding() { return adding; }

    void setKind(int kind) {
        newKind = kind;
        if (selected >= 0) {
            zones.get(selected).kind = kind;
            changed();
        }
    }

    void removeSelected() {
        if (selected < 0) return;
        zones.remove(selected);
        select(-1);
        changed();
    }

    private void select(int z) {
        selected = z;
        if (z >= 0) newKind = zones.get(z).kind;
        invalidate();
        if (listener != null) listener.selected(z);
    }

    private void changed() {
        invalidate();
        if (listener != null) listener.zonesChanged();
    }

    private int zoneAt(float x, float y) {
        toBitmap(x, y);
        for (int i = zones.size() - 1; i >= 0; i--) if (zones.get(i).rect.contains(point[0], point[1])) return i;
        return -1;
    }

    // ------------------------------------------------------------- zoom

    /** Room round the page while editing, so the handles at its edges can be held. */
    private float margin() { return mode != VIEW ? 20 * density : 0; }

    private float scale() {
        float[] v = new float[9];
        matrix.getValues(v);
        return v[Matrix.MSCALE_X];
    }

    private void fit() {
        if (bitmap == null || getWidth() == 0) { invalidate(); return; }
        float m = margin();
        float w = getWidth() - 2 * m, h = getHeight() - 2 * m;
        fitScale = Math.min(w / bitmap.getWidth(), h / bitmap.getHeight());
        matrix.setScale(fitScale, fitScale);
        matrix.postTranslate(m + (w - bitmap.getWidth() * fitScale) / 2, m + (h - bitmap.getHeight() * fitScale) / 2);
        invalidate();
    }

    private void zoomBy(float factor, float x, float y) {
        if (bitmap == null) return;
        float scale = scale();
        float to = Math.max(fitScale, Math.min(scale * factor, fitScale * MAX_ZOOM));
        matrix.postScale(to / scale, to / scale, x, y);
        keepInView();
    }

    /** The page centred where it is smaller than the view, else covering it. */
    private void keepInView() {
        if (bitmap == null) return;
        mapped.set(0, 0, bitmap.getWidth(), bitmap.getHeight());
        matrix.mapRect(mapped);
        float m = margin();
        float left = m, top = m, right = getWidth() - m, bottom = getHeight() - m;
        float dx = 0, dy = 0;
        if (mapped.width() <= right - left) dx = (left + right) / 2 - mapped.centerX();
        else if (mapped.left > left) dx = left - mapped.left;
        else if (mapped.right < right) dx = right - mapped.right;
        if (mapped.height() <= bottom - top) dy = (top + bottom) / 2 - mapped.centerY();
        else if (mapped.top > top) dy = top - mapped.top;
        else if (mapped.bottom < bottom) dy = bottom - mapped.bottom;
        matrix.postTranslate(dx, dy);
        invalidate();
    }

    @Override
    protected void onSizeChanged(int w, int h, int oldw, int oldh) {
        super.onSizeChanged(w, h, oldw, oldh);
        fit();
    }

    // ------------------------------------------------------------- drawing

    @Override
    protected void onDraw(Canvas canvas) {
        if (bitmap == null) return;
        canvas.drawBitmap(bitmap, matrix, image);
        if (mode == CROP) drawCrop(canvas);
        else if (mode == ZONES) drawZones(canvas);
    }

    private void drawCrop(Canvas canvas) {
        float[] q = quad.clone();
        matrix.mapPoints(q);
        path.reset();
        path.setFillType(Path.FillType.EVEN_ODD);
        path.addRect(0, 0, getWidth(), getHeight(), Path.Direction.CW);
        path.moveTo(q[0], q[1]);
        for (int i = 1; i < 4; i++) path.lineTo(q[2 * i], q[2 * i + 1]);
        path.close();
        canvas.drawPath(path, dim);
        line.setColor(Color.WHITE);
        path.reset();
        path.moveTo(q[0], q[1]);
        for (int i = 1; i < 4; i++) path.lineTo(q[2 * i], q[2 * i + 1]);
        path.close();
        canvas.drawPath(path, line);
        for (int i = 0; i < 4; i++) {
            int j = (i + 1) % 4;
            dot(canvas, q[2 * i], q[2 * i + 1], 9);
            dot(canvas, (q[2 * i] + q[2 * j]) / 2, (q[2 * i + 1] + q[2 * j + 1]) / 2, 6);
        }
    }

    private void dot(Canvas canvas, float x, float y, float r) {
        canvas.drawCircle(x, y, r * density, handle);
        line.setColor(Color.WHITE);
        canvas.drawCircle(x, y, r * density, line);
    }

    private void drawZones(Canvas canvas) {
        for (int i = 0; i < zones.size(); i++) {
            Zone z = zones.get(i);
            int colour = COLOURS[z.kind];
            mapped.set(z.rect);
            matrix.mapRect(mapped);
            fill.setColor(colour & 0x00FFFFFF | 0x30000000);
            canvas.drawRect(mapped, fill);
            line.setColor(colour);
            line.setStrokeWidth((i == selected ? 3 : 2) * density);
            canvas.drawRect(mapped, line);
            line.setStrokeWidth(2 * density);
            String text = (i + 1) + " " + kindNames[z.kind];
            float pad = 3 * density, tw = label.measureText(text), th = label.getTextSize();
            fill.setColor(colour);
            canvas.drawRect(mapped.left, mapped.top, mapped.left + tw + 2 * pad, mapped.top + th + 2 * pad, fill);
            canvas.drawText(text, mapped.left + pad, mapped.top + pad + th * 0.85f, label);
            if (i == selected) {
                float cx = mapped.centerX(), cy = mapped.centerY();
                for (float[] p : new float[][]{{mapped.left, mapped.top}, {mapped.right, mapped.top},
                        {mapped.right, mapped.bottom}, {mapped.left, mapped.bottom}, {cx, mapped.top},
                        {cx, mapped.bottom}, {mapped.left, cy}, {mapped.right, cy}}) {
                    canvas.drawCircle(p[0], p[1], 7 * density, fill);
                    line.setColor(Color.WHITE);
                    canvas.drawCircle(p[0], p[1], 7 * density, line);
                }
            }
        }
    }

    // ------------------------------------------------------------- touch

    private void toBitmap(float x, float y) {
        matrix.invert(inverse);
        point[0] = x;
        point[1] = y;
        inverse.mapPoints(point);
    }

    /** What the finger at (x, y) on the view takes hold of. */
    private void grab(float x, float y) {
        grip = NONE;
        float near = 28 * density;
        if (mode == CROP) {
            float[] q = quad.clone();
            matrix.mapPoints(q);
            float best = near;
            for (int i = 0; i < 4; i++) {
                int j = (i + 1) % 4;
                float d = (float) Math.hypot(x - q[2 * i], y - q[2 * i + 1]);
                if (d < best) { best = d; grip = CORNER; gripWhich = i; }
                d = (float) Math.hypot(x - (q[2 * i] + q[2 * j]) / 2, y - (q[2 * i + 1] + q[2 * j + 1]) / 2);
                if (d < best) { best = d; grip = SIDE; gripWhich = i; }
            }
        } else if (mode == ZONES) {
            if (adding) {
                toBitmap(x, y);
                float px = clampX(point[0]), py = clampY(point[1]);
                zones.add(new Zone(newKind, new RectF(px, py, px, py)));
                selected = zones.size() - 1;
                grip = DRAW;
            } else if (selected >= 0) {
                mapped.set(zones.get(selected).rect);
                matrix.mapRect(mapped);
                boolean inX = x > mapped.left - near && x < mapped.right + near;
                boolean inY = y > mapped.top - near && y < mapped.bottom + near;
                int sides = 0;
                if (inY && Math.abs(x - mapped.left) < near) sides |= LEFT;
                else if (inY && Math.abs(x - mapped.right) < near) sides |= RIGHT;
                if (inX && Math.abs(y - mapped.top) < near) sides |= TOP;
                else if (inX && Math.abs(y - mapped.bottom) < near) sides |= BOTTOM;
                if (sides != 0) { grip = RESIZE; gripWhich = sides; }
                else if (mapped.contains(x, y)) grip = MOVE;
            }
        }
        toBitmap(x, y);
        lastX = startX = point[0];
        lastY = startY = point[1];
    }

    private float clampX(float x) { return Math.max(0, Math.min(bitmap.getWidth(), x)); }
    private float clampY(float y) { return Math.max(0, Math.min(bitmap.getHeight(), y)); }

    private void dragTo(float x, float y) {
        toBitmap(x, y);
        float px = clampX(point[0]), py = clampY(point[1]);
        float dx = px - lastX, dy = py - lastY;
        float least = 24 * density / scale();	// no smaller than that on the screen
        switch (grip) {
            case CORNER:
                quad[2 * gripWhich] = px;
                quad[2 * gripWhich + 1] = py;
                break;
            case SIDE: {
                int i = gripWhich, j = (i + 1) % 4;
                // the side's two corners together, each kept on the bitmap
                float mx = dx, my = dy;
                for (int k : new int[]{i, j}) {
                    mx = Math.max(-quad[2 * k], Math.min(bitmap.getWidth() - quad[2 * k], mx));
                    my = Math.max(-quad[2 * k + 1], Math.min(bitmap.getHeight() - quad[2 * k + 1], my));
                }
                for (int k : new int[]{i, j}) { quad[2 * k] += mx; quad[2 * k + 1] += my; }
                break;
            }
            case DRAW: {
                RectF r = zones.get(selected).rect;
                r.set(Math.min(startX, px), Math.min(startY, py), Math.max(startX, px), Math.max(startY, py));
                break;
            }
            case RESIZE: {
                RectF r = zones.get(selected).rect;
                if ((gripWhich & LEFT) != 0) r.left = Math.min(px, r.right - least);
                if ((gripWhich & RIGHT) != 0) r.right = Math.max(px, r.left + least);
                if ((gripWhich & TOP) != 0) r.top = Math.min(py, r.bottom - least);
                if ((gripWhich & BOTTOM) != 0) r.bottom = Math.max(py, r.top + least);
                r.set(clampX(r.left), clampY(r.top), clampX(r.right), clampY(r.bottom));
                break;
            }
            case MOVE: {
                RectF r = zones.get(selected).rect;
                float mx = Math.max(-r.left, Math.min(bitmap.getWidth() - r.right, dx));
                float my = Math.max(-r.top, Math.min(bitmap.getHeight() - r.bottom, dy));
                r.offset(mx, my);
                break;
            }
            default:
                break;
        }
        lastX = px;
        lastY = py;
        invalidate();
    }

    /** The finger let go of what it held. */
    private void release(boolean cancelled) {
        int was = grip;
        grip = NONE;
        if (was == DRAW) {
            adding = false;
            RectF r = zones.get(selected).rect;
            float least = 16 * density / scale();
            if (cancelled || r.width() < least || r.height() < least) {
                zones.remove(selected);
                select(-1);
                return;
            }
            select(selected);
            changed();
        } else if (was == RESIZE || was == MOVE) changed();
    }

    @Override
    public boolean onTouchEvent(MotionEvent e) {
        if (bitmap == null) return false;
        switch (e.getActionMasked()) {
            case MotionEvent.ACTION_DOWN:
                grab(e.getX(), e.getY());
                break;
            case MotionEvent.ACTION_POINTER_DOWN:
                if (grip != NONE) release(true);	// a second finger: zooming
                break;
            case MotionEvent.ACTION_MOVE:
                if (grip != NONE) { dragTo(e.getX(), e.getY()); return true; }
                break;
            case MotionEvent.ACTION_UP:
            case MotionEvent.ACTION_CANCEL:
                if (grip != NONE) { release(e.getActionMasked() == MotionEvent.ACTION_CANCEL); return true; }
                break;
            default:
                break;
        }
        if (grip != NONE) return true;
        scaler.onTouchEvent(e);
        if (!scaler.isInProgress()) gestures.onTouchEvent(e);
        return true;
    }
}
