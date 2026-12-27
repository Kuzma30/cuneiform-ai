package org.cuneiform.ocr;

/**
 * A page photographed at an angle, straightened: its four corners found on
 * the photo and the page drawn as the rectangle it is.
 *
 * The page is the large bright part of the photo, against a darker table:
 * on a copy about 500 pixels long, the bright part (Otsu's threshold) that
 * is the largest, with the letters inside it filled in. Its corners are the
 * points furthest out towards each corner of the photo, and it has to be a
 * four-sided shape for them: a convex quadrilateral that covers almost all
 * of it, with no corner cut off by the frame and no angle far from square.
 * Otherwise (the page fills the photo, its edges are lost, something else
 * is in the way) the photo is left as it is.
 *
 * The rectangle's sides are those of the page as it is, not as photographed:
 * its ratio comes from the corners and the camera's focal length (Zhang and
 * He, "Whiteboard scanning and image enhancement", 2007), the principal
 * point taken at the photo's centre; when that cannot be worked out, the
 * mean lengths of opposite sides.
 *
 * No Android in here: tested on the computer as it is.
 */
final class PageFinder {
    private static final int SIDE = 512;	// the copy the page is looked for on
    private static final int MAX_SIDE = 6000;	// as Pages.MAX_SIDE: Cuneiform's coordinates are 16 bit

    private PageFinder() {}

    /** The straightened page: its pixels, width and height. */
    static final class Page {
        final byte[] grey;
        final int width, height;
        Page(byte[] grey, int width, int height) { this.grey = grey; this.width = width; this.height = height; }
    }

    /** The page straightened, or null when the photo shows no page edges to go by. */
    static Page straighten(byte[] grey, int w, int h) {
        double[] corners = find(grey, w, h);
        if (corners == null) return null;
        int[] size = rectangle(corners, w, h);
        if (size == null) return null;
        return new Page(warp(grey, w, h, corners, size[0], size[1]), size[0], size[1]);
    }

    /**
     * The page's corners on the photo (top left, top right, bottom right,
     * bottom left: x, y each), or null.
     */
    static double[] find(byte[] grey, int w, int h) {
        int step = Math.max(1, (Math.max(w, h) + SIDE - 1) / SIDE);
        int sw = w / step, sh = h / step;
        if (sw < 32 || sh < 32) return null;
        // the copy: each cell's mean, smoothed a little
        int[] small = new int[sw * sh];
        for (int sy = 0; sy < sh; sy++)
            for (int sx = 0; sx < sw; sx++) {
                int sum = 0;
                for (int y = sy * step; y < (sy + 1) * step; y++)
                    for (int x = sx * step, p = y * w + x; x < (sx + 1) * step; x++, p++) sum += grey[p] & 0xFF;
                small[sy * sw + sx] = sum / (step * step);
            }
        small = blur(small, sw, sh);
        int[] hist = new int[256];
        for (int v : small) hist[v]++;
        int threshold = PageCleaner.otsu(hist);
        // the bright parts, and the largest of them
        int[] label = new int[sw * sh];
        int[] queue = new int[sw * sh];
        int best = 0, bestSize = 0, labels = 0;
        for (int start = 0; start < label.length; start++) {
            if (label[start] != 0 || small[start] <= threshold) continue;
            int id = ++labels, n = 0, head = 0;
            label[start] = id;
            queue[n++] = start;
            while (head < n) {
                int p = queue[head++], x = p % sw, y = p / sw;
                if (x > 0) n = visit(p - 1, id, threshold, small, label, queue, n);
                if (x < sw - 1) n = visit(p + 1, id, threshold, small, label, queue, n);
                if (y > 0) n = visit(p - sw, id, threshold, small, label, queue, n);
                if (y < sh - 1) n = visit(p + sw, id, threshold, small, label, queue, n);
            }
            if (n > bestSize) { bestSize = n; best = id; }
        }
        if (bestSize < label.length / 5) return null;	// too small to be the page
        // the page with the holes its letters make filled: what the outside
        // (from the copy's edges) does not reach
        boolean[] outside = new boolean[sw * sh];
        int n = 0, head = 0;
        for (int x = 0; x < sw; x++) { n = edge(x, best, label, outside, queue, n); n = edge((sh - 1) * sw + x, best, label, outside, queue, n); }
        for (int y = 0; y < sh; y++) { n = edge(y * sw, best, label, outside, queue, n); n = edge(y * sw + sw - 1, best, label, outside, queue, n); }
        while (head < n) {
            int p = queue[head++], x = p % sw, y = p / sw;
            if (x > 0) n = edge(p - 1, best, label, outside, queue, n);
            if (x < sw - 1) n = edge(p + 1, best, label, outside, queue, n);
            if (y > 0) n = edge(p - sw, best, label, outside, queue, n);
            if (y < sh - 1) n = edge(p + sw, best, label, outside, queue, n);
        }
        // its corners: furthest out towards each corner of the copy
        double[] score = {Double.MAX_VALUE, -Double.MAX_VALUE, -Double.MAX_VALUE, Double.MAX_VALUE};
        int[] cx = new int[4], cy = new int[4];
        long area = 0;
        int touches = 0;
        for (int y = 0; y < sh; y++)
            for (int x = 0; x < sw; x++) {
                if (outside[y * sw + x]) continue;
                area++;
                if (x == 0 || y == 0 || x == sw - 1 || y == sh - 1) touches++;
                double sum = x + y, diff = x - y;
                if (sum < score[0]) { score[0] = sum; cx[0] = x; cy[0] = y; }		// top left
                if (diff > score[1]) { score[1] = diff; cx[1] = x; cy[1] = y; }		// top right
                if (sum > score[2]) { score[2] = sum; cx[2] = x; cy[2] = y; }		// bottom right
                if (diff < score[3]) { score[3] = diff; cx[3] = x; cy[3] = y; }	// bottom left
            }
        // a page cut by the frame has no corners of its own there
        if (touches > (sw + sh) / 8) return null;
        if (!onEdges(cx, cy, outside, sw, sh)) return null;
        double[] q = new double[8];
        for (int i = 0; i < 4; i++) { q[2 * i] = (cx[i] + 0.5) * step; q[2 * i + 1] = (cy[i] + 0.5) * step; }
        if (!plausible(q, area * (double) step * step, w, h)) return null;
        return q;
    }

    /**
     * Every side runs along the page's edge: the page just inside it, the
     * table just outside, nearly all the way. (A corner of the page lost in
     * shadow puts a "corner" inside the page, and a side across it.)
     */
    private static boolean onEdges(int[] cx, int[] cy, boolean[] outside, int sw, int sh) {
        double mx = 0, my = 0;
        for (int i = 0; i < 4; i++) { mx += cx[i] / 4.0; my += cy[i] / 4.0; }
        int gap = Math.max(2, Math.min(sw, sh) / 100);
        for (int i = 0; i < 4; i++) {
            int j = (i + 1) % 4;
            double dx = cx[j] - cx[i], dy = cy[j] - cy[i], length = Math.hypot(dx, dy);
            if (length < 8) return false;
            double nx = dy / length, ny = -dx / length;	// a normal, turned outwards
            if (((cx[i] + cx[j]) / 2.0 - mx) * nx + ((cy[i] + cy[j]) / 2.0 - my) * ny < 0) { nx = -nx; ny = -ny; }
            int good = 0, samples = 40;
            for (int s = 0; s < samples; s++) {
                double f = 0.1 + 0.8 * s / (samples - 1);
                double x = cx[i] + dx * f, y = cy[i] + dy * f;
                if (isOutside(x + nx * gap, y + ny * gap, outside, sw, sh)
                    && !isOutside(x - nx * gap, y - ny * gap, outside, sw, sh)) good++;
            }
            if (good < samples * 0.85) return false;
        }
        return true;
    }

    private static boolean isOutside(double x, double y, boolean[] outside, int sw, int sh) {
        int ix = (int) Math.round(x), iy = (int) Math.round(y);
        return ix < 0 || iy < 0 || ix >= sw || iy >= sh || outside[iy * sw + ix];
    }

    private static int visit(int p, int id, int threshold, int[] small, int[] label, int[] queue, int n) {
        if (label[p] == 0 && small[p] > threshold) { label[p] = id; queue[n++] = p; }
        return n;
    }

    private static int edge(int p, int page, int[] label, boolean[] outside, int[] queue, int n) {
        if (!outside[p] && label[p] != page) { outside[p] = true; queue[n++] = p; }
        return n;
    }

    /** A convex four-sided page that covers its bright part, with no angle far from square. */
    private static boolean plausible(double[] q, double area, int w, int h) {
        double quadArea = 0;
        int sign = 0;
        for (int i = 0; i < 4; i++) {
            double ax = q[2 * i], ay = q[2 * i + 1];
            double bx = q[2 * ((i + 1) % 4)], by = q[2 * ((i + 1) % 4) + 1];
            double cx = q[2 * ((i + 2) % 4)], cy = q[2 * ((i + 2) % 4) + 1];
            quadArea += ax * by - bx * ay;
            double cross = (bx - ax) * (cy - by) - (by - ay) * (cx - bx);
            int s = cross > 0 ? 1 : cross < 0 ? -1 : 0;
            if (s == 0 || (sign != 0 && s != sign)) return false;	// not convex
            sign = s;
            // the angle at b
            double ux = ax - bx, uy = ay - by, vx = cx - bx, vy = cy - by;
            double cos = (ux * vx + uy * vy) / Math.sqrt((ux * ux + uy * uy) * (vx * vx + vy * vy));
            if (Math.abs(cos) > Math.cos(Math.toRadians(50))) return false;	// outside 50..130 degrees
        }
        quadArea = Math.abs(quadArea) / 2;
        // the page is that shape (its bright part fills the quadrilateral),
        // and big enough to be one
        return quadArea > 0.2 * w * h && area > 0.92 * quadArea && area < 1.08 * quadArea;
    }

    /** The page's width and height as it is, from its corners on the photo. */
    static int[] rectangle(double[] q, int w, int h) {
        double top = dist(q, 0, 1), bottom = dist(q, 3, 2), left = dist(q, 0, 3), right = dist(q, 1, 2);
        double width = (top + bottom) / 2, height = (left + right) / 2;
        double ratio = trueRatio(q, w, h);	// width / height
        if (ratio > 0) {
            // the larger of the two measured lengths kept, the other by the ratio
            if (width / height > ratio) height = width / ratio;
            else width = height * ratio;
        }
        // not larger than the photo's own pixels give (Cuneiform's 16 bit coordinates too)
        double scale = Math.min(1.0, Math.min(MAX_SIDE / Math.max(width, height),
            Math.sqrt((double) w * h / (width * height))));
        int rw = (int) Math.round(width * scale), rh = (int) Math.round(height * scale);
        return rw < 16 || rh < 16 ? null : new int[]{rw, rh};
    }

    /**
     * The page's width over its height from the corners of its photo (Zhang
     * and He): the focal length from the two vanishing points, then the
     * ratio; 0 if the corners do not give one (a page photographed square on,
     * where the sides do not meet, has its measured ratio).
     */
    static double trueRatio(double[] q, int w, int h) {
        double u0 = w / 2.0, v0 = h / 2.0;
        // corners as the paper numbers them: m1 top left, m2 top right,
        // m3 bottom left, m4 bottom right; centred on the principal point
        double[] m1 = {q[0] - u0, q[1] - v0, 1}, m2 = {q[2] - u0, q[3] - v0, 1};
        double[] m3 = {q[6] - u0, q[7] - v0, 1}, m4 = {q[4] - u0, q[5] - v0, 1};
        double k2 = dot(cross(m1, m4), m3) / dot(cross(m2, m4), m3);
        double k3 = dot(cross(m1, m4), m2) / dot(cross(m3, m4), m2);
        double[] n2 = sub(scale(m2, k2), m1), n3 = sub(scale(m3, k3), m1);
        double f2 = -(n2[0] * n3[0] + n2[1] * n3[1]) / (n2[2] * n3[2]);
        if (!(f2 > 0) || Double.isInfinite(f2)) return 0;
        double f = Math.sqrt(f2);
        // a focal length far from a phone camera's (about 0.5 to 2 photo widths): no use
        double side = Math.max(w, h);
        if (f < 0.3 * side || f > 5 * side) return 0;
        double a = n2[0] * n2[0] / f2 + n2[1] * n2[1] / f2 + n2[2] * n2[2];
        double b = n3[0] * n3[0] / f2 + n3[1] * n3[1] / f2 + n3[2] * n3[2];
        double ratio = Math.sqrt(a / b);
        return ratio > 0.2 && ratio < 5 ? ratio : 0;
    }

    /** The photo's quadrilateral 'q' drawn as a rectangle of rw x rh (bilinear). */
    static byte[] warp(byte[] grey, int w, int h, double[] q, int rw, int rh) {
        double[] m = homography(rw, rh, q);
        byte[] out = new byte[rw * rh];
        for (int v = 0; v < rh; v++) {
            double y0 = v + 0.5;
            for (int u = 0; u < rw; u++) {
                double x0 = u + 0.5;
                double d = m[6] * x0 + m[7] * y0 + 1;
                double x = (m[0] * x0 + m[1] * y0 + m[2]) / d - 0.5;
                double y = (m[3] * x0 + m[4] * y0 + m[5]) / d - 0.5;
                int ix = (int) Math.floor(x), iy = (int) Math.floor(y);
                if (ix < 0 || iy < 0 || ix >= w - 1 || iy >= h - 1) { out[v * rw + u] = (byte) 255; continue; }
                double tx = x - ix, ty = y - iy;
                int p = iy * w + ix;
                double top = (grey[p] & 0xFF) * (1 - tx) + (grey[p + 1] & 0xFF) * tx;
                double bottom = (grey[p + w] & 0xFF) * (1 - tx) + (grey[p + w + 1] & 0xFF) * tx;
                out[v * rw + u] = (byte) Math.round(top * (1 - ty) + bottom * ty);
            }
        }
        return out;
    }

    /** The perspective that takes the rectangle rw x rh to the quadrilateral q. */
    private static double[] homography(int rw, int rh, double[] q) {
        double[][] from = {{0, 0}, {rw, 0}, {rw, rh}, {0, rh}};
        double[][] a = new double[8][9];
        for (int i = 0; i < 4; i++) {
            double x = from[i][0], y = from[i][1], u = q[2 * i], v = q[2 * i + 1];
            a[2 * i] = new double[]{x, y, 1, 0, 0, 0, -u * x, -u * y, u};
            a[2 * i + 1] = new double[]{0, 0, 0, x, y, 1, -v * x, -v * y, v};
        }
        // Gauss-Jordan with partial pivoting
        for (int c = 0; c < 8; c++) {
            int pivot = c;
            for (int r = c + 1; r < 8; r++) if (Math.abs(a[r][c]) > Math.abs(a[pivot][c])) pivot = r;
            double[] t = a[c]; a[c] = a[pivot]; a[pivot] = t;
            for (int r = 0; r < 8; r++) {
                if (r == c) continue;
                double f = a[r][c] / a[c][c];
                for (int k = c; k < 9; k++) a[r][k] -= f * a[c][k];
            }
        }
        double[] m = new double[8];
        for (int i = 0; i < 8; i++) m[i] = a[i][8] / a[i][i];
        return m;
    }

    private static int[] blur(int[] a, int w, int h) {
        int[] out = new int[a.length];
        for (int y = 0; y < h; y++)
            for (int x = 0; x < w; x++) {
                int s = 0, n = 0;
                for (int dy = -1; dy <= 1; dy++)
                    for (int dx = -1; dx <= 1; dx++) {
                        int xx = x + dx, yy = y + dy;
                        if (xx < 0 || yy < 0 || xx >= w || yy >= h) continue;
                        s += a[yy * w + xx]; n++;
                    }
                out[y * w + x] = s / n;
            }
        return out;
    }

    private static double dist(double[] q, int i, int j) { return Math.hypot(q[2 * i] - q[2 * j], q[2 * i + 1] - q[2 * j + 1]); }
    private static double[] cross(double[] a, double[] b) { return new double[]{a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]}; }
    private static double dot(double[] a, double[] b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }
    private static double[] scale(double[] a, double k) { return new double[]{a[0] * k, a[1] * k, a[2] * k}; }
    private static double[] sub(double[] a, double[] b) { return new double[]{a[0] - b[0], a[1] - b[1], a[2] - b[2]}; }
}
