package org.cuneiform.ocr;

/**
 * A photo of a page to black text on white paper, before Cuneiform reads it.
 *
 * Cuneiform finds the ink by one threshold over the page, made for scans:
 * on a photo, lit unevenly, the dark side of the paper goes black with the
 * text and the light side's thin letters go white. So the paper's own
 * brightness is found first (the brightest near each point, smoothed) and
 * the page divided by it, which leaves white paper all over; then one
 * threshold (Otsu's) between paper and ink. A scan, evenly lit, comes out
 * as Cuneiform would have read it.
 *
 * No Android in here: tested on the computer as it is.
 */
final class PageCleaner {
    private static final int STEP = 8;	// the paper is found on a copy this many times smaller

    private PageCleaner() {}

    /** 'grey' (w x h, row by row, 0 black..255 white) cleaned in place: 0 or 255. */
    static void clean(byte[] grey, int w, int h) {
        if (w < 2 * STEP || h < 2 * STEP) return;
        int sw = (w + STEP - 1) / STEP, sh = (h + STEP - 1) / STEP;
        float[] small = new float[sw * sh];
        // the small copy: each cell's mean
        for (int sy = 0; sy < sh; sy++) {
            int y0 = sy * STEP, y1 = Math.min(h, y0 + STEP);
            for (int sx = 0; sx < sw; sx++) {
                int x0 = sx * STEP, x1 = Math.min(w, x0 + STEP);
                int sum = 0;
                for (int y = y0; y < y1; y++)
                    for (int x = x0, p = y * w + x0; x < x1; x++, p++) sum += grey[p] & 0xFF;
                small[sy * sw + sx] = (float) sum / ((y1 - y0) * (x1 - x0));
            }
        }
        // the paper: the brightest within a window of about 4% of the page
        // (wider than a letter), then smoothed so it has no edges
        int k = Math.max(1, (int) (Math.min(w, h) * 0.04) / STEP / 2);
        float[] paper = maxFilter(small, sw, sh, k);
        for (int pass = 0; pass < 3; pass++) paper = boxBlur(paper, sw, sh, k);
        // the page divided by its paper, and its histogram
        int[] hist = new int[256];
        for (int y = 0; y < h; y++) {
            float fy = Math.max(0f, Math.min(sh - 1f, (y + 0.5f) / STEP - 0.5f));
            int y0 = (int) fy, y1 = Math.min(sh - 1, y0 + 1);
            float ty = fy - y0;
            for (int x = 0, p = y * w; x < w; x++, p++) {
                float fx = Math.max(0f, Math.min(sw - 1f, (x + 0.5f) / STEP - 0.5f));
                int x0 = (int) fx, x1 = Math.min(sw - 1, x0 + 1);
                float tx = fx - x0;
                float top = paper[y0 * sw + x0] * (1 - tx) + paper[y0 * sw + x1] * tx;
                float bottom = paper[y1 * sw + x0] * (1 - tx) + paper[y1 * sw + x1] * tx;
                float bg = Math.max(1f, top * (1 - ty) + bottom * ty);
                int v = Math.min(255, Math.round((grey[p] & 0xFF) * 255f / bg));
                grey[p] = (byte) v;
                hist[v]++;
            }
        }
        int threshold = otsu(hist);
        for (int p = 0; p < grey.length; p++)
            grey[p] = (byte) ((grey[p] & 0xFF) > threshold ? 255 : 0);
    }

    /** The largest within k cells (a square), rows then columns. */
    private static float[] maxFilter(float[] a, int w, int h, int k) {
        float[] rows = new float[a.length], out = new float[a.length];
        for (int y = 0; y < h; y++)
            for (int x = 0; x < w; x++) {
                float m = 0;
                for (int i = Math.max(0, x - k), e = Math.min(w - 1, x + k); i <= e; i++) m = Math.max(m, a[y * w + i]);
                rows[y * w + x] = m;
            }
        for (int x = 0; x < w; x++)
            for (int y = 0; y < h; y++) {
                float m = 0;
                for (int i = Math.max(0, y - k), e = Math.min(h - 1, y + k); i <= e; i++) m = Math.max(m, rows[i * w + x]);
                out[y * w + x] = m;
            }
        return out;
    }

    /** The mean within k cells, rows then columns (three of these are near a Gaussian). */
    private static float[] boxBlur(float[] a, int w, int h, int k) {
        float[] rows = new float[a.length], out = new float[a.length];
        for (int y = 0; y < h; y++)
            for (int x = 0; x < w; x++) {
                float s = 0;
                int b = Math.max(0, x - k), e = Math.min(w - 1, x + k);
                for (int i = b; i <= e; i++) s += a[y * w + i];
                rows[y * w + x] = s / (e - b + 1);
            }
        for (int x = 0; x < w; x++)
            for (int y = 0; y < h; y++) {
                float s = 0;
                int b = Math.max(0, y - k), e = Math.min(h - 1, y + k);
                for (int i = b; i <= e; i++) s += rows[i * w + x];
                out[y * w + x] = s / (e - b + 1);
            }
        return out;
    }

    /** Otsu's threshold: what splits the histogram into the two most apart classes. */
    static int otsu(int[] hist) {
        long total = 0, sum = 0;
        for (int i = 0; i < 256; i++) { total += hist[i]; sum += (long) i * hist[i]; }
        long below = 0, sumBelow = 0;
        double best = -1;
        int threshold = 127;
        for (int t = 0; t < 255; t++) {
            below += hist[t];
            sumBelow += (long) t * hist[t];
            long above = total - below;
            if (below == 0 || above == 0) continue;
            double mb = (double) sumBelow / below, ma = (double) (sum - sumBelow) / above;
            double between = (double) below * above * (mb - ma) * (mb - ma);
            if (between > best) { best = between; threshold = t; }
        }
        return threshold;
    }
}
