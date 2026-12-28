# Cuneiform OCR for Android

A small app around Cuneiform: open a picture or a PDF file (or share one to
the app, or take a photo of a page), choose the language (or leave it
Automatic: Cuneiform reads a strip of the page in its languages and keeps the
one that reads best, and the app says which), and read the text;
the result can be copied, shared or saved as text, a Word document, a
searchable PDF or HTML. Tap the preview (or "Zoom in / crop") to look at
the pages closely: pinch or double-tap to zoom, drag to move, flip through
the pages of a PDF file. "Crop" shows the photo as it was taken (a PDF page
as drawn) with a frame of four corners where the page was found: put the
corners on the page's corners and "Cut out" squares and cleans the page
again from them ("Automatic": as the app found it). "Zones" marks the parts
of the page to read, each text, a table or a picture, read in their order
(`cuneiform --zones`): "+ Zone" and drag across the part; tap one to move or
size it or change its kind. "The page is a table" reads the page as one table
(`cuneiform --table`): its cells go into the Word and PDF results as a table.

Recognition is the same as on the desktop: the app runs Cuneiform's command
line program, which the APK carries as `lib/<abi>/libcuneiform_exe.so` with the
libraries it needs (Android installs only `lib*.so` files from an APK, and lets
an app run programs only from its library folder); the recognizer's data
files (50 MB) are in the APK's assets and are copied to the app's files on
first use. Pictures are turned upright by their EXIF orientation; a page
photographed at an angle, its edges against a darker table, is drawn square on
(PageFinder.java: its corners, its true proportions from them and the camera's
focal length; a photo with no clear page edges is left as it is); then cleaned to
black text on white paper and given to Cuneiform as grey BMP files: a photo's
uneven light (a darker side, shadowed corners) is evened out by dividing the
page by its paper's own brightness, then one threshold (Otsu's) parts ink from
paper (PageCleaner.java). Cuneiform's own threshold is made for scans, and on
photos lost letters on the light side and the dark side both. Text lines that curve
near a book's spine are made straight again by the lines themselves
(Dewarper.java, as Leptonica's dewarping): each line's course, from those the
shift of every point of the page, which is drawn back by it; only when the
lines are curved and come out straighter (each band of columns has its own
shifts, so lines that wave or bow round a bottle are straightened as well);
where the letters come out pressed together (a bottle's sides, the spine)
the page is widened by how close the strokes are. PDF pages are drawn by Android at 300 dpi, so PDF
files of text without a scan are read too. Cuneiform also straightens and turns
pages itself (`--deskew`, `--orientation`).

Android 7.0 (API 24) and later; arm64-v8a and x86_64 (the emulator) by
default.

## Building

You need JDK 17, the Android SDK (platform 35) and NDK 28, and CMake 3.10 or
later on `PATH` (or in `$CMAKE`):

    cd android
    echo "sdk.dir=$ANDROID_HOME" > local.properties
    ./gradlew assembleDebug            # app/build/outputs/apk/debug/app-debug.apk
    ./gradlew assembleDebug -Pabis=arm64-v8a,armeabi-v7a,x86_64,x86

The Gradle build runs `build-native.sh`, which builds Cuneiform with the NDK
for each ABI under `app/build/cuneiform` and strips the libraries. A release
APK (`assembleRelease`) has to be signed with your own key
(`apksigner sign --ks my.keystore app-release-unsigned.apk`).

Install with `adb install app/build/outputs/apk/debug/app-debug.apk`.

## Ready-made APK

`apk/cuneiform-ocr-1.2.8.apk` is a built APK (arm64-v8a and x86_64, signed
with a debug key: for installing by hand, not for an app store). Copy it to
the phone and open it there (allow installing apps from that source), or
`adb install apk/cuneiform-ocr-1.2.8.apk`. Android will not install it over
a copy of the app signed with another key: uninstall that first.
