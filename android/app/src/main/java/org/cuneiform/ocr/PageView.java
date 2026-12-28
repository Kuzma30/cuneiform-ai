package org.cuneiform.ocr;

import android.content.Context;
import android.graphics.Bitmap;
import android.graphics.Canvas;
import android.graphics.Color;
import android.graphics.Matrix;
import android.graphics.Paint;
import android.graphics.RectF;
import android.util.AttributeSet;
import android.view.GestureDetector;
import android.view.MotionEvent;
import android.view.ScaleGestureDetector;
import android.view.View;

/**
 * A page to look at closely: two fingers zoom it, one moves it, a double tap
 * zooms in where it is tapped (and out again). When cropping, a frame over
 * the page has its sides and corners to drag; the page outside it is dimmed.
 */
public class PageView extends View {
    private static final float MAX_ZOOM = 10f;	// over the page fitted on the screen
    private static final int LEFT = 1, TOP = 2, RIGHT = 4, BOTTOM = 8;

    private Bitmap bitmap;
    private final Matrix matrix = new Matrix();	// bitmap to view
    private final Matrix inverse = new Matrix();
    private float fitScale = 1f;
    private boolean cropping;
    private final RectF crop = new RectF();	// in the bitmap's pixels
    private int drag;	// the frame's sides being dragged (LEFT | TOP ...), 0: none

    private final float density;
    private final Paint image = new Paint(Paint.FILTER_BITMAP_FLAG);
    private final Paint dim = new Paint();
    private final Paint frame = new Paint(Paint.ANTI_ALIAS_FLAG);
    private final Paint handle = new Paint(Paint.ANTI_ALIAS_FLAG);
    private final ScaleGestureDetector scaler;
    private final GestureDetector gestures;
    private final float[] point = new float[2];
    private final RectF mapped = new RectF();

    public PageView(Context context) { this(context, null); }

    public PageView(Context context, AttributeSet attrs) {
        super(context, attrs);
        density = context.getResources().getDisplayMetrics().density;
        dim.setColor(0x99000000);
        frame.setColor(Color.WHITE);
        frame.setStyle(Paint.Style.STROKE);
        frame.setStrokeWidth(2 * density);
        handle.setColor(0xFF00897B);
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
            public boolean onDoubleTap(MotionEvent e) {
                float scale = scale();
                if (scale > fitScale * 1.2f) fit();
                else zoomBy(3f, e.getX(), e.getY());
                return true;
            }
        });
        setBackgroundColor(0xFF303030);
    }

    /** Shows 'b' fitted on the view, the frame round all of it. */
    void setBitmap(Bitmap b) {
        bitmap = b;
        if (b != null) crop.set(0, 0, b.getWidth(), b.getHeight());
        fit();
    }

    Bitmap getBitmap() { return bitmap; }

    void setCropping(boolean on) {
        cropping = on;
        drag = 0;
        if (bitmap != null && on) crop.set(0, 0, bitmap.getWidth(), bitmap.getHeight());
        fit();
    }

    boolean isCropping() { return cropping; }

    /** The frame, in the bitmap's pixels. */
    RectF getCrop() { return new RectF(crop); }

    void setCrop(RectF r) {
        if (bitmap == null) return;
        crop.set(Math.max(0, r.left), Math.max(0, r.top), Math.min(bitmap.getWidth(), r.right), Math.min(bitmap.getHeight(), r.bottom));
        if (crop.width() < 1 || crop.height() < 1) crop.set(0, 0, bitmap.getWidth(), bitmap.getHeight());
        invalidate();
    }

    /** Room round the page while cropping, so the frame's handles can be held. */
    private float margin() { return cropping ? 20 * density : 0; }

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

    @Override
    protected void onDraw(Canvas canvas) {
        if (bitmap == null) return;
        canvas.drawBitmap(bitmap, matrix, image);
        if (!cropping) return;
        mapped.set(crop);
        matrix.mapRect(mapped);
        int w = getWidth(), h = getHeight();
        canvas.drawRect(0, 0, w, mapped.top, dim);
        canvas.drawRect(0, mapped.bottom, w, h, dim);
        canvas.drawRect(0, mapped.top, mapped.left, mapped.bottom, dim);
        canvas.drawRect(mapped.right, mapped.top, w, mapped.bottom, dim);
        canvas.drawRect(mapped, frame);
        float r = 7 * density;
        float cx = mapped.centerX(), cy = mapped.centerY();
        float[][] at = {
            {mapped.left, mapped.top}, {mapped.right, mapped.top}, {mapped.right, mapped.bottom}, {mapped.left, mapped.bottom},
            {cx, mapped.top}, {cx, mapped.bottom}, {mapped.left, cy}, {mapped.right, cy},
        };
        for (float[] p : at) {
            canvas.drawCircle(p[0], p[1], r, handle);
            canvas.drawCircle(p[0], p[1], r, frame);
        }
    }

    /** The frame's sides near (x, y) on the view. */
    private int sidesAt(float x, float y) {
        mapped.set(crop);
        matrix.mapRect(mapped);
        float near = 24 * density;
        boolean inX = x > mapped.left - near && x < mapped.right + near;
        boolean inY = y > mapped.top - near && y < mapped.bottom + near;
        int sides = 0;
        if (inY && Math.abs(x - mapped.left) < near) sides |= LEFT;
        else if (inY && Math.abs(x - mapped.right) < near) sides |= RIGHT;
        if (inX && Math.abs(y - mapped.top) < near) sides |= TOP;
        else if (inX && Math.abs(y - mapped.bottom) < near) sides |= BOTTOM;
        return sides;
    }

    private void dragTo(float x, float y) {
        matrix.invert(inverse);
        point[0] = x;
        point[1] = y;
        inverse.mapPoints(point);
        float px = Math.max(0, Math.min(point[0], bitmap.getWidth()));
        float py = Math.max(0, Math.min(point[1], bitmap.getHeight()));
        float least = 24 * density / scale();	// the frame no smaller than that on the screen
        if ((drag & LEFT) != 0) crop.left = Math.min(px, crop.right - least);
        if ((drag & RIGHT) != 0) crop.right = Math.max(px, crop.left + least);
        if ((drag & TOP) != 0) crop.top = Math.min(py, crop.bottom - least);
        if ((drag & BOTTOM) != 0) crop.bottom = Math.max(py, crop.top + least);
        crop.left = Math.max(0, crop.left);
        crop.top = Math.max(0, crop.top);
        crop.right = Math.min(bitmap.getWidth(), crop.right);
        crop.bottom = Math.min(bitmap.getHeight(), crop.bottom);
        invalidate();
    }

    @Override
    public boolean onTouchEvent(MotionEvent e) {
        if (bitmap == null) return false;
        switch (e.getActionMasked()) {
            case MotionEvent.ACTION_DOWN:
                drag = cropping ? sidesAt(e.getX(), e.getY()) : 0;
                break;
            case MotionEvent.ACTION_POINTER_DOWN:
                drag = 0;	// a second finger: zooming
                break;
            case MotionEvent.ACTION_MOVE:
                if (drag != 0) { dragTo(e.getX(), e.getY()); return true; }
                break;
            case MotionEvent.ACTION_UP:
            case MotionEvent.ACTION_CANCEL:
                if (drag != 0) { drag = 0; return true; }
                break;
            default:
                break;
        }
        if (drag != 0) return true;
        scaler.onTouchEvent(e);
        if (!scaler.isInProgress()) gestures.onTouchEvent(e);
        return true;
    }
}
