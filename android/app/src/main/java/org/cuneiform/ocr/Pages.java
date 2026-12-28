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
            // a page photographed at an angle, drawn square on
            PageFinder.Page page = PageFinder.straighten(grey, w, h);
            if (page != null) { grey = page.grey; w = page.width; h = page.height; }
            PageCleaner.clean(grey, w, h);
            // lines curved near a book's spine, made straight
            byte[] flat = Dewarper.flatten(grey, w, h);
            if (flat != null) grey = flat;
            writeGreyBmp(grey, w, h, f, 300);
            pages.add(f);
            if (progress != null) progress.page(1, 1);
        }
        if (pages.isEmpty()) throw new IOException("the file has no pages");
        return pages;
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

    /** The page as it was prepared, before it was cropped. */
    private static File original(File page) { return new File(page.getPath() + ".orig"); }

    static boolean isCropped(File page) { return original(page).isFile(); }

    /**
     * The prepared page (a BMP of writeGreyBmp's) cut down to the rectangle
     * x, y, w, h of its pixels; the page as prepared is kept for restore().
     */
    static void crop(File page, int x, int y, int w, int h) throws IOException {
        int pw, ph, dpi, offset;
        byte[] pixels;
        try (RandomAccessFile f = new RandomAccessFile(page, "r")) {
            byte[] head = new byte[54];
            f.readFully(head);
            offset = get32(head, 10);
            pw = get32(head, 18);
            ph = get32(head, 22);
            if (head[28] != 8 || ph <= 0) throw new IOException("not a page of this app");
            dpi = (int) Math.round(get32(head, 38) * 0.0254);
            x = Math.max(0, Math.min(x, pw - 1));
            y = Math.max(0, Math.min(y, ph - 1));
            w = Math.max(1, Math.min(w, pw - x));
            h = Math.max(1, Math.min(h, ph - y));
            int stride = (pw + 3) & ~3;
            pixels = new byte[w * h];
            byte[] row = new byte[stride];
            for (int r = 0; r < h; r++) {
                // rows are kept bottom up
                f.seek(offset + (long) (ph - 1 - (y + r)) * stride);
                f.readFully(row);
                System.arraycopy(row, x, pixels, r * w, w);
            }
        }
        File orig = original(page);
        if (!orig.isFile() && !page.renameTo(orig)) throw new IOException("cannot keep the page as it was");
        writeGreyBmp(pixels, w, h, page, dpi > 0 ? dpi : 300);
    }

    /** The page as it was prepared, if it was cropped. */
    static void restore(File page) throws IOException {
        File orig = original(page);
        if (!orig.isFile()) return;
        if (page.exists() && !page.delete() || !orig.renameTo(page)) throw new IOException("cannot restore the page");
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
