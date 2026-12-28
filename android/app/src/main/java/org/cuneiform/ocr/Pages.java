package org.cuneiform.ocr;

import android.content.ContentResolver;
import android.graphics.Bitmap;
import android.graphics.BitmapFactory;
import android.graphics.Color;
import android.graphics.Matrix;
import android.graphics.pdf.PdfRenderer;
import android.media.ExifInterface;
import android.net.Uri;
import android.os.ParcelFileDescriptor;

import java.io.BufferedOutputStream;
import java.io.File;
import java.io.FileOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.io.OutputStream;
import java.io.RandomAccessFile;
import java.util.ArrayList;
import java.util.List;

/**
 * Pictures and PDF files as the pages Cuneiform reads: 8 bit grey BMP files
 * with their resolution in the header, as Cuneiform sizes letters by it.
 * A photo is turned upright by its EXIF orientation, straightened when
 * the page was photographed at an angle (PageFinder) and cleaned to black
 * text on white paper (PageCleaner: Cuneiform's threshold is made for
 * evenly lit scans), its lines straightened where they curve near a book's
 * spine (Dewarper); a PDF page is drawn at 300 dpi, so PDF files of text
 * without a scan read as well.
 */
final class Pages {
    static final int MAX_SIDE = 6000;	// Cuneiform's coordinates are 16 bit
    static final int MAX_PDF_PAGES = 200;
    static final int PDF_DPI = 300;

    interface Progress { void page(int done, int total); }

    private Pages() {}

    static boolean isPdf(ContentResolver resolver, Uri uri) {
        String type = resolver.getType(uri);
        if ("application/pdf".equals(type)) return true;
        String path = uri.getLastPathSegment();
        return type == null && path != null && path.toLowerCase().endsWith(".pdf");
    }

    /** The pages of the file at 'uri' as page-001.bmp, ... in 'dir' (emptied first). */
    static List<File> prepare(ContentResolver resolver, Uri uri, File dir, Progress progress) throws IOException {
        if (dir.isDirectory()) {
            File[] old = dir.listFiles();
            if (old != null) for (File f : old) f.delete();
        } else if (!dir.mkdirs()) throw new IOException("cannot create " + dir);
        List<File> pages = new ArrayList<>();
        if (isPdf(resolver, uri)) {
            try (ParcelFileDescriptor fd = resolver.openFileDescriptor(uri, "r")) {
                if (fd == null) throw new IOException("cannot open the PDF file");
                try (PdfRenderer pdf = new PdfRenderer(fd)) {
                    int count = Math.min(pdf.getPageCount(), MAX_PDF_PAGES);
                    for (int i = 0; i < count; i++) {
                        try (PdfRenderer.Page page = pdf.openPage(i)) {
                            double scale = PDF_DPI / 72.0;
                            int w = (int) Math.round(page.getWidth() * scale), h = (int) Math.round(page.getHeight() * scale);
                            double fit = Math.min(1.0, (double) MAX_SIDE / Math.max(w, h));
                            w = Math.max(1, (int) (w * fit));
                            h = Math.max(1, (int) (h * fit));
                            Bitmap b = Bitmap.createBitmap(w, h, Bitmap.Config.ARGB_8888);
                            b.eraseColor(Color.WHITE);
                            page.render(b, null, null, PdfRenderer.Page.RENDER_MODE_FOR_PRINT);
                            File f = new File(dir, String.format(java.util.Locale.ROOT, "page-%03d.bmp", i + 1));
                            writeGreyBmp(b, f, (int) Math.round(PDF_DPI * fit));
                            b.recycle();
                            pages.add(f);
                        }
                        if (progress != null) progress.page(i + 1, count);
                    }
                }
            }
        } else {
            Bitmap b = decode(resolver, uri);
            File f = new File(dir, "page-001.bmp");
            int w = b.getWidth(), h = b.getHeight();
            byte[] grey = grey(b);
            b.recycle();
            // the photo as it was, to crop it by hand later
            writeGreyBmp(grey, w, h, source(f), 300);
            photo(grey, w, h, null, f);
            pages.add(f);
            if (progress != null) progress.page(1, 1);
        }
        if (pages.isEmpty()) throw new IOException("the file has no pages");
        return pages;
    }

    /**
     * A photo made a page: drawn square on from its corners 'q' (on the
     * photo: top left, top right, bottom right, bottom left, x and y each),
     * or, with none, from the corners PageFinder finds (the whole photo when
     * it finds none: those are kept for cropping by hand); cleaned to black
     * on white, its curved lines straightened and pressed letters widened.
     */
    private static void photo(byte[] grey, int w, int h, double[] q, File page) throws IOException {
        boolean auto = q == null;
        if (auto) q = PageFinder.find(grey, w, h);
        int[] size = q == null || isWhole(q, w, h) ? null : PageFinder.rectangle(q, w, h);
        if (size != null) {
            grey = PageFinder.warp(grey, w, h, q, size[0], size[1]);
            w = size[0];
            h = size[1];
        } else if (q != null && !isWhole(q, w, h)) {
            if (!auto) throw new IOException("the frame is too small");
            q = null;
        }
        if (q == null) q = new double[]{0, 0, w, 0, w, h, 0, h};
        PageCleaner.clean(grey, w, h);
        // lines curved (near a book's spine, round a bottle, waves), made straight
        byte[] flat = Dewarper.flatten(grey, w, h);
        if (flat != null) grey = flat;
        // letters pressed together where the paper turns away, widened
        PageFinder.Page wide = Dewarper.unroll(grey, w, h);
        if (wide != null) { grey = wide.grey; w = wide.width; h = wide.height; }
        writeGreyBmp(grey, w, h, page, 300);
        saveCorners(page, q, !auto);
        zonesFile(page).delete();	// they were of the page as it was
    }

    private static boolean isWhole(double[] q, int w, int h) {
        double[] whole = {0, 0, w, 0, w, h, 0, h};
        for (int i = 0; i < 8; i++) if (Math.abs(q[i] - whole[i]) > 0.5) return false;
        return true;
    }

    // ------------------------------------------------------------- by hand

    /** The photo a page was made from (before it was squared, cleaned ...). */
    private static File source(File page) { return new File(page.getPath() + ".src"); }

    /** A PDF page as it was drawn, before it was cropped. */
    private static File original(File page) { return new File(page.getPath() + ".orig"); }

    private static File cornersFile(File page) { return new File(page.getPath() + ".corners"); }

    private static File zonesFile(File page) { return new File(page.getPath() + ".zones"); }

    /** The page was made from a photo (cleaned and straightened when cropped). */
    static boolean isPhoto(File page) { return source(page).isFile(); }

    /** What a page is cropped from: the photo, the PDF page as drawn, or the page itself. */
    static File uncropped(File page) {
        File s = source(page);
        if (s.isFile()) return s;
        File o = original(page);
        return o.isFile() ? o : page;
    }

    /** The page was cropped by hand. */
    static boolean isCropped(File page) {
        double[] q = new double[8];
        return readCorners(page, q) == Boolean.TRUE;
    }

    /** The corners the page was cut out by, on uncropped(page), or null when none were kept. */
    static double[] corners(File page) {
        double[] q = new double[8];
        return readCorners(page, q) != null ? q : null;
    }

    /** The corners into q; whether they were set by hand; null when there are none. */
    private static Boolean readCorners(File page, double[] q) {
        File f = cornersFile(page);
        if (!f.isFile()) return null;
        try (java.util.Scanner in = new java.util.Scanner(f, "UTF-8")) {
            in.useLocale(java.util.Locale.ROOT);
            for (int i = 0; i < 8; i++) q[i] = in.nextDouble();
            return "hand".equals(in.next());
        } catch (IOException | RuntimeException e) {
            return null;
        }
    }

    private static void saveCorners(File page, double[] q, boolean byHand) throws IOException {
        StringBuilder s = new StringBuilder();
        for (double v : q) s.append(String.format(java.util.Locale.ROOT, "%.1f ", v));
        s.append(byHand ? "hand\n" : "auto\n");
        try (OutputStream out = new FileOutputStream(cornersFile(page))) { out.write(s.toString().getBytes("UTF-8")); }
    }

    /**
     * The page cut out of what it was made from by the corners 'q' (on
     * uncropped(page)): a photo is squared from them and prepared again, a
     * PDF page cut and squared. Its zones go.
     */
    static void cropTo(File page, double[] q) throws IOException {
        if (isPhoto(page)) {
            PageFinder.Page src = readGreyBmp(source(page));
            photo(src.grey, src.width, src.height, q, page);
            return;
        }
        File orig = original(page);
        if (!orig.isFile() && !page.renameTo(orig)) throw new IOException("cannot keep the page as it was");
        PageFinder.Page src = readGreyBmp(orig);
        int dpi = dpiOf(orig);
        byte[] grey = src.grey;
        int w = src.width, h = src.height;
        if (!isWhole(q, w, h)) {
            int[] size = PageFinder.rectangle(q, w, h);
            if (size == null) throw new IOException("the frame is too small");
            grey = PageFinder.warp(grey, w, h, q, size[0], size[1]);
            w = size[0];
            h = size[1];
        }
        writeGreyBmp(grey, w, h, page, dpi);
        saveCorners(page, q, true);
        zonesFile(page).delete();
    }

    /** The page as it was first prepared (a photo: by the corners found in it). */
    static void restore(File page) throws IOException {
        if (isPhoto(page)) {
            PageFinder.Page src = readGreyBmp(source(page));
            photo(src.grey, src.width, src.height, null, page);
            return;
        }
        File orig = original(page);
        if (orig.isFile()) {
            if (page.exists() && !page.delete() || !orig.renameTo(page)) throw new IOException("cannot restore the page");
        }
        cornersFile(page).delete();
        zonesFile(page).delete();
    }

    /** A part of a page the user marked: its kind (text, table, picture) and pixels. */
    static final class Zone {
        final String kind;
        final int left, top, width, height;
        Zone(String kind, int left, int top, int width, int height) {
            this.kind = kind; this.left = left; this.top = top; this.width = width; this.height = height;
        }
    }

    static List<Zone> zones(File page) {
        List<Zone> out = new ArrayList<>();
        File f = zonesFile(page);
        if (!f.isFile()) return out;
        try (java.util.Scanner in = new java.util.Scanner(f, "UTF-8")) {
            while (in.hasNext()) out.add(new Zone(in.next(), in.nextInt(), in.nextInt(), in.nextInt(), in.nextInt()));
        } catch (IOException | RuntimeException e) {
            // as far as it could be read
        }
        return out;
    }

    static void saveZones(File page, List<Zone> zones) throws IOException {
        File f = zonesFile(page);
        if (zones.isEmpty()) { f.delete(); return; }
        StringBuilder s = new StringBuilder();
        for (Zone z : zones) s.append(z.kind).append(' ').append(z.left).append(' ').append(z.top).append(' ')
            .append(z.width).append(' ').append(z.height).append('\n');
        try (OutputStream out = new FileOutputStream(f)) { out.write(s.toString().getBytes("UTF-8")); }
    }

    /** One of this app's grey BMP files read back. */
    static PageFinder.Page readGreyBmp(File f) throws IOException {
        try (RandomAccessFile in = new RandomAccessFile(f, "r")) {
            byte[] head = new byte[54];
            in.readFully(head);
            int offset = get32(head, 10), w = get32(head, 18), h = get32(head, 22);
            if (head[28] != 8 || w <= 0 || h <= 0) throw new IOException("not a page of this app");
            int stride = (w + 3) & ~3;
            byte[] grey = new byte[w * h];
            byte[] row = new byte[stride];
            in.seek(offset);
            for (int y = h - 1; y >= 0; y--) {	// bottom up
                in.readFully(row);
                System.arraycopy(row, 0, grey, y * w, w);
            }
            return new PageFinder.Page(grey, w, h);
        }
    }

    private static int dpiOf(File f) throws IOException {
        try (RandomAccessFile in = new RandomAccessFile(f, "r")) {
            byte[] head = new byte[54];
            in.readFully(head);
            int dpi = (int) Math.round(get32(head, 38) * 0.0254);
            return dpi > 0 ? dpi : 300;
        }
    }

    /** A preview of a prepared page, at most 'side' pixels long. */
    static Bitmap preview(File page, int side) {
        BitmapFactory.Options o = new BitmapFactory.Options();
        o.inJustDecodeBounds = true;
        BitmapFactory.decodeFile(page.getPath(), o);
        o.inSampleSize = sample(o.outWidth, o.outHeight, side);
        o.inJustDecodeBounds = false;
        return BitmapFactory.decodeFile(page.getPath(), o);
    }

    /** A prepared page for zooming into: at most 'side' pixels long, 2 bytes a pixel. */
    static Bitmap full(File page, int side) {
        BitmapFactory.Options o = new BitmapFactory.Options();
        o.inJustDecodeBounds = true;
        BitmapFactory.decodeFile(page.getPath(), o);
        if (o.outWidth <= 0 || o.outHeight <= 0) return null;
        o.inSampleSize = sample(o.outWidth, o.outHeight, side);
        o.inJustDecodeBounds = false;
        o.inPreferredConfig = Bitmap.Config.RGB_565;
        return BitmapFactory.decodeFile(page.getPath(), o);
    }

    /** The prepared page's size: width, height. */
    static int[] size(File page) throws IOException {
        try (RandomAccessFile f = new RandomAccessFile(page, "r")) {
            byte[] head = new byte[54];
            f.readFully(head);
            return new int[]{get32(head, 18), Math.abs(get32(head, 22))};
        }
    }

    private static int get32(byte[] b, int at) {
        return (b[at] & 0xFF) | (b[at + 1] & 0xFF) << 8 | (b[at + 2] & 0xFF) << 16 | b[at + 3] << 24;
    }

    private static Bitmap decode(ContentResolver resolver, Uri uri) throws IOException {
        BitmapFactory.Options o = new BitmapFactory.Options();
        o.inJustDecodeBounds = true;
        try (InputStream in = resolver.openInputStream(uri)) { BitmapFactory.decodeStream(in, null, o); }
        if (o.outWidth <= 0 || o.outHeight <= 0) throw new IOException("not a picture Android can read");
        o.inSampleSize = sample(o.outWidth, o.outHeight, MAX_SIDE);
        o.inJustDecodeBounds = false;
        Bitmap b;
        try (InputStream in = resolver.openInputStream(uri)) { b = BitmapFactory.decodeStream(in, null, o); }
        if (b == null) throw new IOException("not a picture Android can read");
        int degrees = 0;
        try (InputStream in = resolver.openInputStream(uri)) {
            if (in != null) {
                int orientation = new ExifInterface(in).getAttributeInt(ExifInterface.TAG_ORIENTATION, ExifInterface.ORIENTATION_NORMAL);
                degrees = orientation == ExifInterface.ORIENTATION_ROTATE_90 ? 90
                    : orientation == ExifInterface.ORIENTATION_ROTATE_180 ? 180
                    : orientation == ExifInterface.ORIENTATION_ROTATE_270 ? 270 : 0;
            }
        } catch (IOException | RuntimeException ignored) {
            // no EXIF: as it is
        }
        if (degrees != 0) {
            Matrix m = new Matrix();
            m.postRotate(degrees);
            Bitmap turned = Bitmap.createBitmap(b, 0, 0, b.getWidth(), b.getHeight(), m, true);
            if (turned != b) b.recycle();
            b = turned;
        }
        return b;
    }

    private static int sample(int w, int h, int side) {
        int s = 1;
        while (Math.max(w, h) / s > side) s *= 2;
        return s;
    }

    /** The picture in grey, row by row (0 black..255 white); transparent parts are paper. */
    static byte[] grey(Bitmap b) {
        int w = b.getWidth(), h = b.getHeight();
        byte[] grey = new byte[w * h];
        int[] pixels = new int[w];
        for (int y = 0; y < h; y++) {
            b.getPixels(pixels, 0, w, 0, y, w, 1);
            for (int x = 0; x < w; x++) grey[y * w + x] = greyOf(pixels[x]);
        }
        return grey;
    }

    private static byte greyOf(int c) {
        int a = c >>> 24;
        int grey = (((c >> 16) & 0xFF) * 299 + ((c >> 8) & 0xFF) * 587 + (c & 0xFF) * 114) / 1000;
        return (byte) ((grey * a + 255 * (255 - a)) / 255);
    }

    /** 8 bit grey BMP of a grey picture (w x h, row by row). */
    static void writeGreyBmp(byte[] grey, int w, int h, File f, int dpi) throws IOException {
        try (OutputStream out = new BufferedOutputStream(new FileOutputStream(f), 1 << 16)) {
            out.write(bmpHead(w, h, dpi));
            byte[] row = new byte[(w + 3) & ~3];
            for (int y = h - 1; y >= 0; y--) {
                System.arraycopy(grey, y * w, row, 0, w);
                out.write(row);
            }
        }
    }

    /** 8 bit grey BMP (a grey palette), rows bottom up, padded to 4 bytes. */
    static void writeGreyBmp(Bitmap b, File f, int dpi) throws IOException {
        int w = b.getWidth(), h = b.getHeight();
        int stride = (w + 3) & ~3;
        int[] pixels = new int[w];
        byte[] row = new byte[stride];
        try (OutputStream out = new BufferedOutputStream(new FileOutputStream(f), 1 << 16)) {
            out.write(bmpHead(w, h, dpi));
            for (int y = h - 1; y >= 0; y--) {
                b.getPixels(pixels, 0, w, 0, y, w, 1);
                for (int x = 0; x < w; x++) row[x] = greyOf(pixels[x]);
                out.write(row);
            }
        }
    }

    private static byte[] bmpHead(int w, int h, int dpi) {
        int stride = (w + 3) & ~3;
        int offset = 14 + 40 + 256 * 4;
        long size = offset + (long) stride * h;
        int ppm = (int) Math.round(dpi / 0.0254);
        byte[] head = new byte[offset];
        head[0] = 'B'; head[1] = 'M';
        put32(head, 2, (int) size);
        put32(head, 10, offset);
        put32(head, 14, 40);
        put32(head, 18, w);
        put32(head, 22, h);
        head[26] = 1;
        head[28] = 8;
        put32(head, 34, stride * h);
        put32(head, 38, ppm);
        put32(head, 42, ppm);
        put32(head, 46, 256);
        for (int i = 0; i < 256; i++) {
            int p = 54 + i * 4;
            head[p] = head[p + 1] = head[p + 2] = (byte) i;
        }
        return head;
    }

    private static void put32(byte[] b, int at, int v) {
        b[at] = (byte) v; b[at + 1] = (byte) (v >> 8); b[at + 2] = (byte) (v >> 16); b[at + 3] = (byte) (v >> 24);
    }
}
