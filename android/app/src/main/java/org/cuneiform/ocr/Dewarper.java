package org.cuneiform.ocr;

import java.util.ArrayList;
import java.util.Arrays;
import java.util.List;

/**
 * Text lines curved near a book's spine, made straight again: the way
 * Leptonica's dewarping does it, by the text lines themselves.
 *
 * On a cleaned page (black ink on white), on a copy at most 1600 pixels
 * long: the letters' usual height; the letters of each line run together
 * (gaps shorter than about a letter filled in along the rows); each such
 * strip wide enough is a text line, and its middle, column by column, its
 * course. A line's course against its height at a column in the flat part
 * of the page says how far up or down the page is shifted there. For each
 * narrow band of columns these shifts, against the lines' heights, are
 * fitted by a parabola, so every point of the page has its shift, also
 * between and beyond the lines; then the page is drawn back by it.
 *
 * The page is changed only when its lines are curved (by more than a third
 * of a letter somewhere), at least four lines say how, and they come out
 * straighter (measured again on the result). Otherwise it stays as it is.
 *
 * Only up and down: near the spine the letters also come out narrower, and
 * stay so (Cuneiform reads narrow letters).
 *
 * No Android in here: tested on the computer as it is.
 */
final class Dewarper {
    private static final int SIDE = 1600;	// the copy the lines are found on

    private Dewarper() {}

    /** The text lines found: each a course y(x) over its columns, on the copy. */
    private static final class Lines {
        int step, sw, sh;
        double letter;	// usual letter height on the copy
        final List<int[]> spans = new ArrayList<>();	// first and last column
        final List<double[]> course = new ArrayList<>();	// middle at each column of the span
    }

    /** The page ('grey', 0 or 255) with its lines straightened, or null to keep it. */
    static byte[] flatten(byte[] grey, int w, int h) {
        Lines lines = findLines(grey, w, h);
        if (lines == null || lines.course.size() < 4) return null;
        float[][] shift = shifts(lines);
        if (shift == null) return null;
        byte[] out = warp(grey, w, h, lines, shift);
        // kept only if its lines come out straighter
        Lines again = findLines(out, w, h);
        double before = curvature(lines), after = again == null ? Double.MAX_VALUE : curvature(again);
        return after < 0.7 * before ? out : null;
    }

    /** The text lines of the page, or null when it has too few letters to go by. */
    private static Lines findLines(byte[] grey, int w, int h) {
        Lines lines = new Lines();
        int step = Math.max(1, (Math.max(w, h) + SIDE - 1) / SIDE);
        int sw = w / step, sh = h / step;
        if (sw < 64 || sh < 64) return null;
        lines.step = step; lines.sw = sw; lines.sh = sh;
        // ink on the copy: a cell with ink in it
        boolean[] ink = new boolean[sw * sh];
        for (int sy = 0; sy < sh; sy++)
            for (int sx = 0; sx < sw; sx++) {
                int dark = 0;
                for (int y = sy * step; y < (sy + 1) * step; y++)
                    for (int x = sx * step, p = y * w + x; x < (sx + 1) * step; x++, p++) if ((grey[p] & 0xFF) < 128) dark++;
                ink[sy * sw + sx] = dark * 4 >= step * step;
            }
        // the letters' usual height: the median of the ink's pieces of letter size
        int[] label = new int[sw * sh];
        int[] queue = new int[sw * sh];
        List<Integer> heights = new ArrayList<>();
        int labels = 0;
        for (int start = 0; start < ink.length; start++) {
            if (!ink[start] || label[start] != 0) continue;
            int id = ++labels, n = 0, head = 0, top = sh, bottom = -1, left = sw, right = -1;
            label[start] = id; queue[n++] = start;
            while (head < n) {
                int p = queue[head++], x = p % sw, y = p / sw;
                top = Math.min(top, y); bottom = Math.max(bottom, y); left = Math.min(left, x); right = Math.max(right, x);
                for (int q : new int[]{x > 0 ? p - 1 : -1, x < sw - 1 ? p + 1 : -1, y > 0 ? p - sw : -1, y < sh - 1 ? p + sw : -1})
                    if (q >= 0 && ink[q] && label[q] == 0) { label[q] = id; queue[n++] = q; }
            }
            int ph = bottom - top + 1, pw = right - left + 1;
            if (ph >= 4 && ph <= sh / 20 && pw <= 4 * ph) heights.add(ph);
        }
        if (heights.size() < 60) return null;
        int[] sorted = heights.stream().mapToInt(Integer::intValue).toArray();
        Arrays.sort(sorted);
        double letter = sorted[sorted.length / 2];
        lines.letter = letter;
        // the letters of a line run together: gaps shorter than a letter filled in
        boolean[] strip = ink.clone();
        int gap = (int) Math.ceil(1.2 * letter);
        for (int y = 0; y < sh; y++) {
            int last = -1;
            for (int x = 0; x < sw; x++) {
                if (!ink[y * sw + x]) continue;
                if (last >= 0 && x - last - 1 <= gap) for (int k = last + 1; k < x; k++) strip[y * sw + k] = true;
                last = x;
            }
        }
        // each strip wide and low enough is a line; its middle column by column
        Arrays.fill(label, 0);
        labels = 0;
        int minWidth = (int) Math.max(8 * letter, sw * 0.25);
        for (int start = 0; start < strip.length; start++) {
            if (!strip[start] || label[start] != 0) continue;
            int id = ++labels, n = 0, head = 0, top = sh, bottom = -1, left = sw, right = -1;
            label[start] = id; queue[n++] = start;
            while (head < n) {
                int p = queue[head++], x = p % sw, y = p / sw;
                top = Math.min(top, y); bottom = Math.max(bottom, y); left = Math.min(left, x); right = Math.max(right, x);
                for (int q : new int[]{x > 0 ? p - 1 : -1, x < sw - 1 ? p + 1 : -1, y > 0 ? p - sw : -1, y < sh - 1 ? p + sw : -1})
                    if (q >= 0 && strip[q] && label[q] == 0) { label[q] = id; queue[n++] = q; }
            }
            int width = right - left + 1;
            if (width < minWidth) continue;
            // the middle of the strip in each column (sum of rows / count)
            double[] sum = new double[width];
            int[] count = new int[width];
            for (int i = 0; i < n; i++) {
                int p = queue[i], x = p % sw - left;
                sum[x] += p / sw; count[x]++;
            }
            double[] middle = new double[width];
            int thick = 0, columns = 0;
            for (int x = 0; x < width; x++) {
                middle[x] = count[x] > 0 ? sum[x] / count[x] : Double.NaN;
                if (count[x] > 0) { columns++; thick += count[x]; }
            }
            // two lines run together are no line (too thick for one)
            if (columns < width * 0.8 || (double) thick / columns > 2.2 * letter) continue;
            lines.spans.add(new int[]{left, right});
            lines.course.add(smooth(middle, (int) Math.max(3, 2 * letter)));
        }
        return lines;
    }

    /** Gaps filled from the sides, then a running mean over 'window' columns. */
    private static double[] smooth(double[] a, int window) {
        double[] filled = a.clone();
        double last = Double.NaN;
        for (int i = 0; i < filled.length; i++) { if (Double.isNaN(filled[i])) filled[i] = last; else last = filled[i]; }
        last = Double.NaN;
        for (int i = filled.length - 1; i >= 0; i--) { if (Double.isNaN(filled[i])) filled[i] = last; else last = filled[i]; }
        double[] out = new double[filled.length];
        int half = window / 2;
        for (int i = 0; i < filled.length; i++) {
            double s = 0; int n = 0;
            for (int k = Math.max(0, i - half); k <= Math.min(filled.length - 1, i + half); k++) { s += filled[k]; n++; }
            out[i] = s / n;
        }
        return out;
    }

    /**
     * The shift of each band of columns (one a letter wide, on the copy):
     * three parabola coefficients in y, and the range of y the lines gave;
     * null when the lines are straight, or too few cross the page's flat part.
     */
    private static float[][] shifts(Lines lines) {
        int sw = lines.sw;
        // the reference column: in the middle half, where most lines are
        int[] cover = new int[sw];
        for (int[] s : lines.spans) for (int x = s[0]; x <= s[1]; x++) cover[x]++;
        int ref = sw / 2;
        for (int x = sw / 4; x < 3 * sw / 4; x++) if (cover[x] > cover[ref]) ref = x;
        List<double[]> course = new ArrayList<>();
        List<int[]> spans = new ArrayList<>();
        List<Double> heights = new ArrayList<>();
        for (int i = 0; i < lines.course.size(); i++) {
            int[] s = lines.spans.get(i);
            if (ref < s[0] || ref > s[1]) continue;
            course.add(lines.course.get(i)); spans.add(s); heights.add(lines.course.get(i)[ref - s[0]]);
        }
        if (course.size() < 4) return null;
        int band = (int) Math.max(2, lines.letter);
        int bands = (sw + band - 1) / band;
        float[][] fit = new float[bands][];
        double most = 0;
        for (int b = 0; b < bands; b++) {
            int x = Math.min(sw - 1, b * band + band / 2);
            List<double[]> points = new ArrayList<>();
            for (int i = 0; i < course.size(); i++) {
                int[] s = spans.get(i);
                if (x < s[0] || x > s[1]) continue;
                double y = heights.get(i), d = course.get(i)[x - s[0]] - y;
                points.add(new double[]{y, d});
                most = Math.max(most, Math.abs(d));
            }
            if (points.size() >= 3) fit[b] = parabola(points, points.size() >= 6);
        }
        if (most < lines.letter / 3) return null;	// straight enough as it is
        // bands with no lines (the margins) as their nearest band with
        int known = -1;
        for (int b = 0; b < bands; b++) if (fit[b] != null) { known = b; break; }
        if (known < 0) return null;
        for (int b = 0; b < bands; b++) if (fit[b] == null) fit[b] = b < known ? fit[known] : fit[b - 1];
        // smoothed across the bands
        float[][] out = new float[bands][5];
        for (int b = 0; b < bands; b++) {
            for (int k = Math.max(0, b - 2); k <= Math.min(bands - 1, b + 2); k++)
                for (int c = 0; c < 5; c++) out[b][c] += fit[k][c];
            int n = Math.min(bands - 1, b + 2) - Math.max(0, b - 2) + 1;
            for (int c = 0; c < 5; c++) out[b][c] /= n;
        }
        return out;
    }

    /** d = a + b y + c y^2 by least squares (c = 0 unless 'curved'), with the y range: {a, b, c, ymin, ymax}. */
    private static float[] parabola(List<double[]> points, boolean curved) {
        int k = curved ? 3 : 2;
        double[][] m = new double[k][k + 1];
        double low = Double.MAX_VALUE, high = -Double.MAX_VALUE;
        for (double[] p : points) {
            double[] row = curved ? new double[]{1, p[0], p[0] * p[0]} : new double[]{1, p[0]};
            for (int i = 0; i < k; i++) {
                for (int j = 0; j < k; j++) m[i][j] += row[i] * row[j];
                m[i][k] += row[i] * p[1];
            }
            low = Math.min(low, p[0]); high = Math.max(high, p[0]);
        }
        for (int c = 0; c < k; c++) {
            int pivot = c;
            for (int r = c + 1; r < k; r++) if (Math.abs(m[r][c]) > Math.abs(m[pivot][c])) pivot = r;
            double[] t = m[c]; m[c] = m[pivot]; m[pivot] = t;
            if (Math.abs(m[c][c]) < 1e-9) return new float[]{0, 0, 0, (float) low, (float) high};
            for (int r = 0; r < k; r++) {
                if (r == c) continue;
                double f = m[r][c] / m[c][c];
                for (int j = c; j <= k; j++) m[r][j] -= f * m[c][j];
            }
        }
        float a = (float) (m[0][k] / m[0][0]), b = (float) (m[1][k] / m[1][1]);
        float c = curved ? (float) (m[2][k] / m[2][2]) : 0;
        return new float[]{a, b, c, (float) low, (float) high};
    }

    /** The page drawn back: each point from where its shift says, on the copy's scale. */
    private static byte[] warp(byte[] grey, int w, int h, Lines lines, float[][] shift) {
        int step = lines.step;
        int band = (int) Math.max(2, lines.letter);
        int bands = shift.length;
        byte[] out = new byte[w * h];
        double[] d = new double[bands];
        for (int y = 0; y < h; y++) {
            double sy = (y + 0.5) / step - 0.5;	// on the copy
            for (int b = 0; b < bands; b++) {
                float[] f = shift[b];
                double yy = Math.max(f[3], Math.min(f[4], sy));	// beyond the lines, as at the last
                d[b] = (f[0] + f[1] * yy + f[2] * yy * yy) * step;
            }
            for (int x = 0; x < w; x++) {
                double bx = ((x + 0.5) / step - 0.5 - band / 2.0) / band;
                int b0 = (int) Math.floor(bx);
                double t = bx - b0;
                double dy = b0 < 0 ? d[0] : b0 >= bands - 1 ? d[bands - 1] : d[b0] * (1 - t) + d[b0 + 1] * t;
                double from = y + dy;
                int iy = (int) Math.floor(from);
                if (iy < 0 || iy >= h - 1) { out[y * w + x] = (byte) 255; continue; }
                double ty = from - iy;
                double v = (grey[iy * w + x] & 0xFF) * (1 - ty) + (grey[(iy + 1) * w + x] & 0xFF) * ty;
                out[y * w + x] = (byte) (v < 128 ? 0 : 255);
            }
        }
        return out;
    }

    /** How curved the lines are: the mean distance of their course from a straight line, in letters. */
    private static double curvature(Lines lines) {
        if (lines.course.isEmpty()) return Double.MAX_VALUE;
        double total = 0;
        for (double[] c : lines.course) {
            int n = c.length;
            double sx = 0, sy = 0, sxx = 0, sxy = 0;
            for (int x = 0; x < n; x++) { sx += x; sy += c[x]; sxx += (double) x * x; sxy += x * c[x]; }
            double slope = (n * sxy - sx * sy) / (n * sxx - sx * sx), at = (sy - slope * sx) / n;
            double s = 0;
            for (int x = 0; x < n; x++) s += Math.abs(c[x] - (at + slope * x));
            total += s / n;
        }
        return total / lines.course.size() / lines.letter;
    }
}
