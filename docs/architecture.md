# Будова Cuneiform

Цей документ описує, з чого складається Cuneiform: як сторінка проходить
крізь рушій, які модулі (бібліотеки) що роблять, які в них класи та
структури даних, і де шукати код, коли треба щось змінити.

Більша частина рушія походить від Cognitive Technologies (1993–2008) і
написана в стилі C: модулі спілкуються через функції з префіксом модуля
(`CPAGE_…`, `CSTR_…`) і непрозорі дескриптори, а не через класи. Класи
C++ є лише в деяких модулях; вони описані в розділах цих модулів. Коментарі
в старому коді часто російською.

Зміст:

1. [Шлях сторінки](#1-шлях-сторінки)
2. [Домовленості модулів](#2-домовленості-модулів)
3. [Основні структури даних](#3-основні-структури-даних)
4. [Модулі](#4-модулі)
5. [Програма cuneiform (CLI)](#5-програма-cuneiform-cli)
6. [Android-застосунок](#6-android-застосунок)
7. [Файли даних](#7-файли-даних)
8. [Тести та інструменти](#8-тести-та-інструменти)
9. [Де що змінювати](#9-де-що-змінювати)

Розташування коду:

| Шлях | Що там |
|---|---|
| `cuneiform_src/cli/cuneiform-cli.cpp` | програма `cuneiform` |
| `cuneiform_src/Kern/<модуль>/` | модулі рушія, кожен — окрема бібліотека |
| `cuneiform_src/Kern/h`, `hh`, `hhh`, `hrk`, `hrkint`, `hrstr`, `include` | спільні заголовки: інтерфейси модулів і типи |
| `headers/cuneiform.h` | встановлюваний заголовок з API PUMA |
| `datafiles/` | таблиці розпізнавачів і словники |
| `android/` | застосунок для Android |
| `tests/`, `tools/` | тести та скрипти, якими переносили код |

---

## 1. Шлях сторінки

```
файл (PNG, TIFF, PDF, ...)
  │  rdoc::ImageFile::Open → rdoc::Image (DIB)                    [rdoc]
  │  CLI: зменшення до 4000 пікселів, поворот, нахил, пошук мови   [cli, rdoc]
  ▼
PUMA_XOpen(DIB)                    зображення → CIMAGE, сторінка → CPAGE  [puma]
  ▼
PUMA_XFinalRecognition
  ├─ Layout()                                                       [puma/partlayout]
  │    BinariseImage                бінаризація (Кронрод/Деза)      [rimage]
  │    RSTUFF_RSNormalise           компоненти, лінії таблиць,      [rstuff → exc, ccom,
  │                                 нахил, автоповорот                rline, lns32, smetric]
  │    RMARKER_PageMarkup           блоки тексту, картинки,         [rmarker → rblock,
  │                                 негативи, таблиці                 rpic, rneg]
  └─ Recognize()                                                    [puma/partrecog]
       ExtractComponents            компоненти тексту               [exc → ccom]
       MakeStrings                  рядки в блоках                  [rselstr → cstr]
       RecognizeStringsPass1/2      літери рядків, два проходи      [rstr → leo, evn32,
                                                                      msk, r35, dif, fon,
                                                                      rling, rbal, pass2]
       RPSTR_CorrectSpell, RCORRKEGL_CorrectKegl,
       RPSTR_CorrectIncline         правопис, кегль, нахил          [rpstr, rcorrkegl]
       RFRMT_Formatter              документ: колонки, абзаци,      [rfrmt → ced]
                                    шрифти, таблиці
  ▼
PUMA_XSave / ROUT_MakeDocPage
  ├─ text, smarttext, html, hocr, rtf, native                      [rout, rfrmt, ced]
  └─ rdoc::Document → WritePdf / WriteDocx / WriteLatex /           [rout → rdoc]
     WriteTsv / WriteCells
```

Дані між етапами лежать у **контейнерах**: зображення в CIMAGE, опис
сторінки (блоки) в CPAGE, компоненти в CCOM, лінії в CLINE, рядки й
літери в CSTR, готовий документ у CED. Етап бере дані з контейнера
попереднього етапу і кладе свої результати в наступний.

---

## 2. Домовленості модулів

Кожен старий модуль має однаковий інтерфейс:

- `XXX_Init(wHeightCode, hStorage)` і `XXX_Done()` — запуск і зупинка
  модуля. PUMA викликає їх для всіх модулів у `ModulesInit` /
  `ModulesDone` (`puma/c/initdone.cpp`).
- `XXX_GetReturnCode()`, `XXX_GetReturnString(code)` — код і текст
  останньої помилки.
- `XXX_SetImportData(type, data)` і `XXX_GetExportData(type, data)` —
  обмін налаштуваннями та вказівниками на функції. Через `GetExportData`
  модуль віддає таблицю своїх функцій, через `SetImportData` отримує
  зворотні виклики (прогрес, налагодження) і параметри (мова, режими).
- Функції оголошуються макросами `XXX_FUNC(тип)` або
  `DEC_FUN(тип, ім'я, параметри)` у заголовку модуля в `hhh/` чи `hrk/`.
- Об'єкти (сторінка, блок, рядок, компонента) видаються як дескриптори
  (`CPAGE_page`, `CSTR_line`, `CCOM_comp*`) і змінюються лише через функції
  модуля.
- `LDPUMA_…` — виклики налагоджувальної оболонки (Snap). У цій збірці вони
  порожні, але лишились у коді.

Новий код (rdoc, частини CLI, Android) написано звичайним C++17 / Java.

---

## 3. Основні структури даних

| Структура | Де | Що це |
|---|---|---|
| `rdoc::Image` | `hhh/rdoc.h` | зображення сторінки як упакований DIB (заголовок, палітра, рядки знизу вгору); те, що бере `PUMA_XOpen` |
| `CCOM_comp` | `hrk/ccomdefs.h` | компонента зв'язності (пляма чорнила): рамка, растр у вигляді інтервалів по рядках, тип (літера, пил, розділовий знак, паличка, велика) |
| `RecRaster` | `h/recdefs.h` | растр однієї літери для розпізнавачів: ширина, висота, біти |
| `RecAlt`, `RecVersions` | `h/recdefs.h` | варіант прочитання (код символу, метод, ймовірність) і список таких варіантів для літери |
| `UniAlt`, `UniVersions` | `h/recdefs.h` | те саме з Unicode-кодом (до 4 байтів) і лігатурою |
| `RecObject` | `h/recdefs.h` | все про літеру для LEO: растр, рамка, варіанти |
| `cell` (`cell_struc`) | `hhh/tigerh/h/struct.h` | клітинка рядка в RSTR: літера чи її частина, ідеальне й реальне положення, базові лінії, до `VERS_IN_CELL` варіантів, прапорці розрізання й склеювання; клітинки зв'язані в список рядка |
| `CSTR_rast_attr` | `hrk/cstrdefs.h` | атрибути растру в рядку CSTR (положення, мова, шрифт, прапорці) |
| `rdoc::Document` | `hhh/rdoc.h` | готовий документ для нових форматів: сторінки → розділи → колонки → блоки (абзаци, таблиці, картинки) → рядки → гліфи з рамками в пікселях |

---

## 4. Модулі

Модулі згруповано за етапами. Для кожного: роль, головні функції та
класи. Каталог `Kern/<ім'я>` відповідає імені модуля в нижньому регістрі.

### 4.1. Керування: PUMA

**puma** — диригент. Відкриває зображення, запускає розмітку і
розпізнавання, зберігає результат. Це API, яким користуються програма
`cuneiform` і зовнішні програми (`headers/cuneiform.h`).

- `main/puma.cpp`: `PUMA_XOpen`, `PUMA_XFinalRecognition`, `PUMA_XSave`,
  `PUMA_XGetDocPage` (сторінка як `rdoc::Page`), `PUMA_Enum*` (мови,
  формати), `BinariseImage`.
- `c/partlayout.cpp`: `Layout()` — бінаризація, RSTUFF, RMARKER.
- `c/partrecog.cpp`: `Recognize()` — компоненти, рядки, два проходи RSTR,
  постобробка, форматування.
- `c/initdone.cpp`: запуск і зупинка всіх модулів.
- `c/out.cpp`: збереження через ROUT.

Класів немає. Стан сторінки зберігається в глобальних `puma_pg` і
`puma_opt` (`h/mpuma.h`).

### 4.2. Контейнери даних

**cimage** — сховище зображень за іменами. Модулі просять у нього
прямокутник зображення, бінарний чи сірий, з маскою або без.

| Клас | Що робить |
|---|---|
| `ImageStore` | все сховище: запис і читання DIB за іменем, читання прямокутників, накладання масок, зворотні виклики читання по рядках для старих модулів |
| `StoredImageList`, `StoredImage` | список збережених зображень і запис про одне (DIB, маски читання й запису) |
| `RectangleMask`, `RectangleMaskLine`, `RectangleMaskSegment` | маска з прямокутників, яка ховає частини зображення; зберігається як рядки з відрізками |

**cpage** — опис сторінки: властивості (`PAGEINFO`: ім'я зображення,
розмір, роздільність, кут) і блоки (текст, картинка, таблиця, лінія) з
даними довільних типів. Має резервні копії стану для повернення назад.

| Клас | Що робить |
|---|---|
| `PageRecord` | сторінка (нащадок `TypedData`): її дані та список блоків |
| `BlockRecord` | блок сторінки (нащадок `TypedData`): тип, номер, прапорці, дані |
| `TypedData` | основа `PageRecord` і `BlockRecord`: дані з типом і розміром, перетворення між типами |
| `TypeNameTable` | реєстр імен внутрішніх типів даних (`CPAGE_GetInternalType`) |
| `PageWithHistory` | сторінка (нащадок `PageRecord`) з резервними копіями (`CPAGE_BackUp`, `CPAGE_Undo`, `CPAGE_Redo`) |

**ccom** — контейнер компонент зв'язності (`CCOM_comp`): створення,
перебір, растр компоненти, з'єднання кількох у растр, «вбиті» компоненти.
Класів немає.

**cline** — контейнер ліній (лінійки таблиць, підкреслення) з подіями та
точками розрізу, які знаходять RLINE і LNS.

| Клас | Що робить |
|---|---|
| `RuledLine` | одна лінія: координати, товщина, тип, її компоненти, події й точки розрізу |
| `LineContainer` | контейнер ліній (`CLINE_handle`), звільняє дочірні об'єкти |
| `LineComponent` | компонента, що лежить на лінії |
| `LineEvent`, `EventInterval` | подія вздовж лінії (місце, де її перетинає щось інше) та її інтервали |
| `LineCutPoint` | точка, де лінію розрізає текст, з напрямком |

**cstr** — контейнер рядків: кожен рядок — двозв'язний список растрів із
варіантами прочитання та атрибутами; також фрагменти (блоки) і порядок
рядків. Сюди RSELSTR кладе рядки, RSTR — прочитані літери, звідси RFRMT
бере текст. Класів немає (`cstr/src/cstr.cpp`, `cgraph.cpp` — граф
варіантів розрізання).

**ctb** — файли бібліотек растрів (`.ctb`): запис, читання, стиснення
растрів літер із підписами. Ними користується FON для кластерів шрифту і
налагоджувальні знімки.

**ced** — модель документа (Cuneiform Editor): сторінка → розділи →
колонки → рамки й таблиці → абзаци → рядки → символи з шрифтами,
кольорами та альтернативами. Читає і пише формат Cuneiform 2000 (`native`,
`.cf`) і RTF (`ced_func_rtf.cpp`). Клас `EDDescrPtr` — вказівник, що
володіє описом абзацу (`ced/h/ced_struct.h`).

**cfio** — файли та пам'ять для старих модулів: виділення пам'яті,
тимчасові файли, «сховища» (кілька файлів в одному).

| Клас | Що робить |
|---|---|
| `StorageManager` | точка входу: пам'ять, файли, сховища |
| `MemoryEntryList`, `MemoryEntry` | список виділених блоків пам'яті |
| `FileEntryList`, `FileEntry` | відкриті файли |
| `StorageEntryList`, `StorageEntry`, `StorageContents` | сховища та їхній вміст |
| `DiskFileRecord`, `EntryHeader` | спільна основа: файл на диску і заголовок запису списку |

### 4.3. Зображення

**rdoc** — новий модуль: зображення на вході, документи на виході
(`hhh/rdoc.h`). Його читачі дають `rdoc::Image`, а письменники пишуть
`rdoc::Document`.

| Клас / функція | Що робить |
|---|---|
| `ImageFile` | файл зображень сторінок: `Open` вибирає читача за вмістом, `PageCount`, `ReadPage(i)`, `Format` |
| `SingleImage` | одне зображення BMP, PNG, JPEG або JPEG 2000 |
| `PnmFile` | PBM, PGM, PPM |
| `TiffFile` | TIFF з кількома сторінками (libtiff) |
| `PdfPages` | власний читач PDF: бере зі сторінки скановане зображення (CCITT, JBIG2, DCT, JPX, Flate); допоміжні `Lexer` (лексер PDF) і `PdfDoc` (таблиця об'єктів, потоки) |
| `PyMuPdfPages` | PDF, намальований PyMuPDF у дочірньому `python3` (сторінки без скану) |
| `jbig2.cpp`: `Reader`, `Bits`, `Mq`, `Huffman`… | декодер JBIG2: арифметичний (MQ) і Хаффманів, генеричні й символьні області |
| `EstimateSkew`, `RotateBy`, `Turn` (`geometry.cpp`) | напрям рядків (нахил, сторінка на боці), поворот на будь-який кут і на 90/180/270 |
| `PdfOut`, `Codes` | `WritePdf`: шукабельний PDF — зображення сторінки з невидимим текстом; `Codes` вибирає шрифт і код для кожного символу |
| `DocxBuilder`, `ZipWriter` | `WriteDocx`: XML документа Word і ZIP-архів для нього |
| `LatexBuilder` | `WriteLatex`: документ LaTeX, картинки в `<ім'я>_files/` |
| `TsvWriter` | `WriteTsv`: слова з рамками й упевненістю, як TSV Tesseract |
| `WriteCells`, `MakeOneTable` (`cells_write.cpp`) | клітинки таблиць, рядок на клітинку; сторінка як одна таблиця (`--table`), в тому числі з колонок слів без ліній |

**rimage** — обробка растру: бінаризація, інверсія, поворот на кут і на
90°.

| Клас | Що робить |
|---|---|
| `RasterProcessor` | точка входу: відкриває вихідний DIB, створює результат, викликає дії |
| `Binarizer` | бінаризація; вибирає один з двох методів |
| `KronrodBinarizer` | обгортка методу Кронрода, не використовується: сам метод (основний для сірих сторінок) — функції `grey_open`, `grey_to`, `grey_from` у `kronrod/grey-wnd.cpp` |
| `DezaBinarizer` | метод Деза |
| `RasterInverter` | інверсія (білий текст на чорному) |
| `RasterRotator` | поворот на довільний кут (`Roll`, `Rotate`, `RotatePoint`) |
| `RasterTurner` | поворот на 90, 180, 270° |
| `ProgressReporter` | зворотні виклики прогресу |

**rdib** — клас `DibImage` (`hhh/ctdib.h`): обгортка над DIB у пам'яті —
заголовок, палітра, доступ до рядків, роздільність.

### 4.4. Підготовка сторінки

**rstuff** — нормалізація перед розміткою (`RSTUFF_RSNormalise`):
витягує компоненти, шукає й прибирає лінії таблиць (`linekiller.cpp`,
`deletelines.cpp`), вимірює нахил, автоматично повертає сторінку,
бінаризує за потреби (`binarise.cpp`). Класів немає.

**exc** (REXC) — виділення компонент зв'язності із зображення в CCOM і
їх грубе розпізнавання подіями: літера чи ні, орієнтація сторінки,
інверсія (`REXC_GetOrient`, `REXC_GetInvertion`).

**rreccom** — розпізнавання компонент у CCOM тими самими таблицями подій
(EVN): для розмітки та визначення мови й орієнтації (`RRECCOM_Recog`,
`RRECCOM_IsLanguage`). Тут таблиця файлів `rec1*.dat` за мовами
(`alphabet.cpp`).

**loc** — виділення компонент з окремого растру (`LOC_CLocomp`), коли
треба розкласти на частини вже вирізаний шматок.

**smetric** — головний нахил сторінки (`SMetric_FindMainSkew`).

**rline** — пошук ліній (`RLINE_SearchLines`) і їх видалення
(`RLINE_DeleteLines`) через LNS.

**lns32** — сам пошук горизонтальних і вертикальних ліній (`LnsExtractLines`,
`LnsGetFragments`): відрізки чорного збираються в таблиці відрізків (у старому коді «бамбук») і ростуть у лінії.

| Клас | Що робить |
|---|---|
| `RowSegmentTable` | відрізки чорного, згруповані за рядками растру (або стовпцями для вертикальних ліній); основа — шаблон `EntryListTable`: таблиця записів, у кожного свій список |
| `RasterSegmentTable` | растр як набір таких відрізків, з посиланнями між сусідніми |
| `LineTable`, `HVSegmentTable` | лінії, зібрані з відрізків; горизонтальний і вертикальний варіанти |
| `LineMoments` | лінія, що росте (`increase`), з перевіркою, чи це справді лінія (`isALine`) |
| `FilterBuffer` | буфер згладжування |
| `ImageLineReader` | читання зображення по рядках через зворотні виклики CIMAGE |
| `BubbleBlock` | блок записів `RomBubble` (пул пам'яті для проміжних даних пошуку ліній), блоки зв'язані в список |
| `XYSize` | розміри по X і Y |

**rverline** — перевірка знайдених ліній (`RVERLINE_MarkLines`): справжня
лінія чи текст.

**rshelllines** — оболонка над лініями для таблиць: формує їх для RMARKER
(клас-структура `CSL_POLY` — багатокутник у `hhh/rshelllinescom.h`).

**rneg** — пошук і розпізнавання негативів (білий текст на темному тлі):
`RNEG_TestForNegative`, `RNEG_RecogNeg`. Клас `NegativeList` — список
знайдених негативів.

**usage** — спільні допоміжні функції для модулів розмітки й ліній:
геометрія, гістограми (`gystogra.cpp`), опис ліній, коди помилок.

### 4.5. Розмітка

**rmarker** — розмітка сторінки (`RMARKER_PageMarkup`): викликає пошук
картинок, негативів, таблиць і текстових блоків; фільтр коротких
вертикальних ліній (`shortverticallinesfilter.cpp`).

**rblock** — текстові блоки (`RBLOCK_ExtractTextBlocks`): дерево розбиття
сторінки на колонки й блоки за білими проміжками і лініями (файли
`lt*.cpp`: `ltroots` — корені компонент, `ltbreak`/`ltibreak` — розрізи,
`lttrees` — дерево блоків, `ltseps` — розділювачі), кут сторінки
(`RBLOCK_GetAnglePage`).

**rpic** — картинки на сторінці (`RPIC_SearchPictures`): прямокутні й
багатокутні.

### 4.6. Рядки

**rselstr** — рядки тексту в блоках (`RSELSTR_ExtractTextStrings`):
поділ блоку на рядки (`se*.cpp`), вертикальні рядки
(`RSELSTR_TestForVertical`, поворот растру), розрізання компонент на межах
таблиць (`RSELSTR_CutCompInTableZones`), запис рядків у CSTR.

| Клас | Що робить |
|---|---|
| `SpecialString`, `SpecialStringList` | рядок, зібраний з компонент, і список таких рядків |
| `SpecialStringDraft`, `SpecialStringDraftList` | заготовка рядка до остаточного поділу і їх список |

**rcutp** — точки розрізу злиплих рядків і компонент
(`RCUTP_CutPoints`, `RCUTP_RSelStr_CP`): де розрізати, коли сусідні рядки
торкаються.

**rbal** — базові лінії рядка (`lin_*.cpp`): верх великих літер (b1),
верх малих (b2), лінія рядка (b3), низ виносних (b4). Від них залежить,
велика це літера чи мала, розділовий знак чи ні.

### 4.7. Розпізнавання літер

**rstr** — найбільший модуль (85 файлів): розпізнає рядки з CSTR
(`RSTR_Recog`). Він розрізає злиплі літери і склеює розірвані, викликає
розпізнавачі окремих літер, перевіряє слова словником, вирішує регістр,
розділові знаки та пробіли. Класів немає; файли за темами:

| Файли | Що роблять |
|---|---|
| `rcm.cpp`, `rstr_con.cpp` | вхід модуля, завантаження таблиць, мови |
| `dm1.cpp`, `dm2.cpp`, `dms.cpp`, `dmbox.cpp`, `dmacc.cpp` | перший прохід рядка: розрізання (`make_all_cuts`), склеювання (`make_all_glues`), пил |
| `cg_*.cpp`, `cutpoint.cpp`, `cutgraph.cpp`, `alcutfun.cpp`, `glue.cpp` | граф розрізів і склеювань, вибір найкращого розрізання |
| `diff*.cpp`, `findiff.cpp` | розрізнення схожих літер за ознаками |
| `stic_*.cpp`, `il1*.cpp`, `baton.cpp` | «палички»: i, l, 1, I, !, t, f |
| `accents.cpp`, `acc_tabs.cpp` | літери з діакритикою |
| `punct.cpp`, `space.cpp`, `spec_sym.cpp`, `tm.cpp` | розділові знаки, пробіли, маркери списків, ™ © ® |
| `erection.cpp`, `erect2.cpp`, `skew.cpp` | курсив і нахил рядка |
| `rstr_p2.cpp`, `p2_*.cpp`, `pass3.cpp` | другий і третій проходи; жирний шрифт, Courier, мова клітинок |
| `passe.cpp`, `context.cpp`, `rcontext.cpp`, `match_wd.cpp` | слова: короткий словник, контекст |
| `fontprop.cpp`, `fontser.cpp`, `prop*.cpp`, `bold.cpp` | властивості шрифту: пропорції, зарубки, жирність |
| `lang_fil.cpp`, `ukr.cpp` | мовні фільтри, українські літери |
| `abris.cpp`, `corners.cpp`, `embbox.cpp` | контур літери, кути, нейромережа BOX |
| `snap*.cpp` | налагоджувальні знімки |

Розпізнавачі окремих літер (кожен дає `RecVersions` для `RecRaster`):

| Модуль | Метод |
|---|---|
| **leo** | диспетчер окремих літер: об'єднує EVN, MSK, R35 для друкованих, рукописних і цифр-індексів (`LEORecogChar`, `LEORecogPrintChar`, `LEORecogInd`) |
| **evn32** | розпізнавання «подіями»: ознаки, які дає прохід растру рядок за рядком, порівнюються з таблицями `rec1*.dat`, `rec2*.dat` |
| **msk** | шаблони-маски (`MSKRecogChar`), таблиці `rec4*.dat` |
| **r35** | растр, зменшений до 3×5 і 16×16, проти еталонів (`R35RecogCharIm3x5`), таблиці `rec3*.dat` |
| **mmx** | скалярні добутки векторів для R35 і нейромереж (назва від колишньої реалізації на MMX; зараз без асемблера) |
| **dif** | розрізнення схожих літер (`DIFPenaltyChar`), окремо «палички» (`DIFStick_expert`), нахил літери |
| **fon** | навчання на шрифті сторінки: літери, прочитані впевнено, кластеризуються, і решта порівнюється з кластерами (`FONRecogChar`, `FONTestChar`); кластери в CTB |
| **pass2** | другий прохід: для кожного слова вибирає між варіантами LEO і FON (шрифту сторінки), перечитує кластерами шрифту розрізані й склеєні літери (`FONRecogBroken`, `FONRecogGlue`), розрізняє російські й англійські слова |
| **rsadd** | змішані мови: порівнює прочитання рядка як російського і як англійського (`RSADD_take`), псевдоніми схожих літер |
| **rling** | словники і перевірка слів (`CheckWord`, `CorrectWord`): основний, додатковий, користувацький |

Класи **rling**:

| Клас | Що робить |
|---|---|
| `SpellChecker` | словники: завантаження (`LoadDictonary`, `LoadSecDictonary`, `LoadUserDictonary`), перевірка і виправлення слова чи цілого рядка |
| `EdBuffer` | рядок у форматі ED (послідовність символів з варіантами й рамками) для перевірки й запису назад |
| `TigerFile` | емуляція файлового введення Tiger (старого рушія) для читання словників |

### 4.8. Після розпізнавання

**rpstr** — постобробка рядків: буквиці (`RPSTR_CollectCapDrops`),
правопис (`RPSTR_CorrectSpell`), нахил (`RPSTR_CorrectIncline`),
вертикальні рядки (`RPSTR_NormalizeVertStr`).

**rcorrkegl** — уточнення кегля (розміру шрифту) по рядках
(`RCORRKEGL_CorrectKegl`).

### 4.9. Документ і вихід

**rfrmt** — форматування (`RFRMT_Formatter`): з рядків CSTR і блоків CPAGE
будує документ CED — колонки, рамки, абзаци, вирівнювання, шрифти,
таблиці (`frmttable.cpp`), картинки (`frmtpict.cpp`); пише RTF
(`RFRMT_SaveRtf`, `creatertf.cpp`). Клас `OwnedPtrVector` — вектор, що
володіє своїми елементами (замість ручного `delete`).

**rout** — вихід із CED: звичайний і «розумний» текст (`text.cpp`),
таблиці текстом, CSV, DBF (`tabletext.cpp`, `tabledbf.cpp`), HTML і hOCR
(`html.cpp`), кодові таблиці (`codetables.cpp`). `ROUT_MakeDocPage`
(`docpage.cpp`) перетворює сторінку на `rdoc::Page` для PDF, DOCX, LaTeX,
TSV.

### 4.10. Інфраструктура

| Модуль / заголовки | Що там |
|---|---|
| **std** | журнал і повідомлення про події: `CPrtEventSender` і нащадки `CPrtSendEventToConsole`, `CPrtSendEventToFile`… розсилають подію в консоль, файл чи обробник; `CPrtTransactionBuffer` накопичує повідомлення; `CTableEvnFiller`, `stdPrtFILE`, `stdPrtConsole` — службові |
| **cpu** | визначення процесора (`cpu.h`) |
| **cfcompat** | заміни функцій Windows API для Linux і Android (`include/cfcompat.h`) |
| `h/freeatexit.h` | `FreeAtExit`: звільняє `malloc`-блоки при виході з області видимості, навіть якщо їх тим часом перевиділили |
| `hh/` | шаблони старого рушія: `XPool` (пул пам'яті), `XStack`, `XMatrix`, `XText`, `XFile`, `XPath`, `XTimer` |
| `hhh/` | інтерфейси модулів, `DibImage`, `rdoc.h`, `tigerh/` (структури Tiger: `cell`, версії) |
| `hrk/`, `hrkint/`, `hrstr/` | інтерфейси контейнерів і розпізнавачів, внутрішні типи RSTR |

---

## 5. Програма cuneiform (CLI)

`cuneiform_src/cli/cuneiform-cli.cpp`, функція `main`:

1. Розбирає параметри (`print_usage` — довідка без параметрів).
2. Для кожного вхідного файлу відкриває `rdoc::ImageFile` і вибирає сторінки
   (`parse_pages`, `-p`).
3. Для кожної сторінки:
   - **розмір** (`loadPage`, `kMaxPageSide`): сторінку, довшу за 4000
     пікселів, `rdoc::Shrink` зменшує усередненням (роздільність —
     пропорційно). Рамки hOCR (`scale_hocr_boxes`) і TSV
     (`rdoc::ScaleBoxes`) повертаються в пікселі завантаженого файлу.
     Див. розділ «Межі розмірів».
   - **геометрія** (`normalizeGeometry`, `Geometry`): `rdoc::EstimateSkew`
     визначає нахил і чи лежить сторінка на боці; повертає на 90/180/270°
     і вирівнює нахил від 6° (пороги `kMinDeskew`, `kDeskewStrength`…);
     перевертання догори дриґом визначається пробним читанням
     (`readSample`, `readability`).
   - **мова** (`detectLanguage`, `guessLanguage`): для `-l auto` читає
     зразок сторінки кількома мовами паралельно в дочірніх процесах
     (`languageTrials`, `TrialJob`) і вибирає мову з найбільшою часткою
     слів, підтверджених словником (`LanguageTrial`, `languageScore`).
     Друкує `Language xxx (... found by reading`.
   - **кілька мов** (`-l A+B`, `parse_languages`, `Languages`): кирилична
     мова з англійською (ukr/bul/srp+eng) читається рушієм у двох абетках,
     як `ruseng` (`PUMA_Word32_SecondLanguage`); решта мов — окремими
     проходами в дочірніх процесах (`readWords` → `PUMA_XGetWords`), і
     `PUMA_XTakeWords` бере з них слова, яких основне прочитання певне
     менше (див. «Кілька мов на сторінці»).
   - **розпізнавання**: `PUMA_XOpen`, `PUMA_XFinalRecognition`.
   - **вихід**: для текстових форматів `PUMA_XSave`; для PDF, DOCX,
     LaTeX, TSV, cells — `PUMA_XGetDocPage` збирає `rdoc::Document`, який
     потім пише `rdoc::Write…`.
4. Кілька сторінок і файлів дають один результат (`join_pages` для
   текстових форматів).

Структури `langlist` і `formatlist` — таблиці мов і форматів для довідки
та розбору `-l`, `-f`.

### Кілька мов на сторінці

Таблиці розпізнавання є за абетками, а не за мовами: латинська (`rec1–3`),
кирилична (`rus`), центральноєвропейська (`cen`), балтійська, турецька, і
`r&e` — кирилиця разом з латиницею. Українська, сербська, болгарська — це
російська з прапорцем (`status_st.langUkr`, `langSer`, `langBul`), що
додає свої літери. Тому є два механізми:

1. **Кирилиця + англійська в рушії.** `ruseng` (`PUMA_LANG_RUSENG`) — це
   російська з `status_st.multy_language`: таблиці `r&e`, рядок
   читається двічі (`pass3`, крок 0 — кирилиця, крок 1 — англійська,
   `CSTR_LINVERS_ENG`), слова обох прочитань стають «петлями»
   (`rstr_make_multylang_loops`), а `rpstr` вибирає для кожного слова
   прочитання, яке підтверджує основний словник або другий, англійський
   (`RLING_CheckSecWord`). `PUMA_Word32_SecondLanguage = PUMA_LANG_ENGLISH`
   вмикає те саме для української, сербської, болгарської:
   `RSTR_Word8_SecondEnglish` (до `RSTR_SetOptions`) ставить
   `multy_language` разом з прапорцем мови, рядок отримує мову `RUSENG`,
   англійський крок іде без прапорця мови (`language_flags_for_english`),
   ROUT шукає слова й у другому словнику (`ROUT_BOOL_SecondDictionary`).
   Після форматування `UnifyScripts` (`puma/c/words.cpp`) дає літерам
   слова одну абетку: однакові на вигляд латинські й кириличні літери
   (o/о, e/е, i/і, …) і 0, 1 серед літер стають літерами абетки решти
   слова, а слово з одних таких літер («i», «a») — абетки сусідів у
   рядку; для української `UkrainianE` ставить «є» там, де таблиці `r&e`
   (у них немає «є») прочитали «е», а словник має слово з «є».
2. **Окремі проходи.** Для решти мов (і англійської окремо, з
   ukr/bul/srp+eng) CLI читає сторінку ще раз кожною мовою в дочірньому
   процесі; `PUMA_XGetWords` віддає слова (`PUMA_Word`: літери з рамками,
   кодом у кодовій сторінці мови, ймовірністю, мовою; чи знає словник).
   `PUMA_XTakeWords` зіставляє слова за рамками (одне слово з перетином від
   60% об'єднання) і бере чуже (`Better`): його знає словник, а своє ні;
   або ні те, ні те, і розпізнавач певніший чужого більш ніж на 10. Чуже в
   іншій абетці — лише від 3 літер і якщо його знає словник або воно
   «охайне» (`Score::plain`: одна абетка, без цифр, регістр слова), а своє
   ні або написане великими там, де чуже — малими; коротке — коли сусіди в
   рядку вже в тій абетці (повторюється, поки слова міняються). Сторінки, прочитаної
   рушієм у двох абетках, це не стосується: між абетками вона вже вибрала.
   Заміна йде в сторінці CED (`CED_GetWords`, `CED_ReplaceWord`), тому всі
   формати отримують результат; кожна літера має свою мову
   (`CEDChar::fontLang`), і ROUT та RTF (`CharCharset`) перекодовують її з
   кодової сторінки її мови.

Межі: український словник (`rec7ukr.dat`) малий і не знає багатьох
коротких і звичайних слів («на», «текст»), тому для української більше
важить вигляд слова, ніж словник.

---

### Межі розмірів

Рушій писали для сканів 300–600 dpi, і в ньому є межі, які сучасне фото
(50–200 Мп) легко перевищує:

| Межа | Де | Що буває понад неї |
|---|---|---|
| 32767 пікселів по стороні, 268 млн пікселів | `rdoc::CheckSize` (читання файлів) | файл не відкривається, з поясненням |
| 8192 рядки і стовпці | Кронрод (`MAX_NI`, `MAX_NJ` у `grey-wnd.cpp`): лічильники `uint16_t`, вікно з 8 блоків по 64000 байт | бінаризація відмовляє, розпізнавання сірої сторінки падає |
| 128 пікселів на букву | масиви абрису (`abris.h`), точки розрізу (`cuthdr.h`, позиції в `char`), гістограми `space.cpp`, буфери паличок `baton.cpp` | ці перевірки пропускаються для більших букв |
| координати `int16_t` | `Rect16` і подібні майже в усіх модулях | до 32767, тобто з запасом над межею Кронрода |

На фото 8000 пікселів по стороні, розпізнаному без зменшення, губилась
десята частина тексту, а на більших знімках ще більше: букви на сотні
пікселів завеликі для розпізнавачів. Зменшені до 3000–4000 пікселів, такі
фото читаються не гірше, ніж в оригінальному розмірі (на `desk` 98.0%
проти 97.5%). Тому CLI зменшує сторінки понад 4000 пікселів (тест
`tests/data/inputs/large.png`: 7200×5700). Однобітну сторінку — у ціле
число разів (`max(2, round(сторона / 4000))`, 600 dpi → 300) і знову в
один біт: з дробовим коефіцієнтом штрихи виходять нерівні, і `m`
читалось як `nx` (97.9% замість 100%). На Android межа — `MAX_SIDE`
6000 (`Pages`, `PageFinder`).

Суми добутків координат (найменші квадрати в `skew.cpp`, `fontprop.cpp`)
і квадратів висот гістограм (`ltwstrip.cpp`) рахуються в `int64_t`: у
32 бітах вони переповнювались уже на фото 12 Мп.

---

## 6. Android-застосунок

`android/app/src/main/java/org/cuneiform/ocr/`. Рушій збирається NDK як
програма `libcuneiform_exe.so` і запускається окремим процесом.

| Клас | Що робить |
|---|---|
| `MainActivity` | єдиний екран: вибір файлу, камера, «Поділитися»; мова (зокрема «Автоматично»), формат; показ тексту, збереження й надсилання результату; розбирає з виводу знайдену мову |
| `CuneiformRunner` | запускає програму рушія з `lib/<abi>/`, при першому запуску копіює файли даних з assets, задає `LD_LIBRARY_PATH`, `CF_DATADIR`, `TMPDIR`; передає рядки виводу програми у `MainActivity` |
| `Pages` | готує сторінки: картинки декодує, повертає за EXIF, переводить у сірий, пропускає через `PageFinder` → `PageCleaner` → `Dewarper` і пише 8-бітний BMP з роздільністю 300 dpi; PDF малює `PdfRenderer` |
| `PageFinder` | сторінка, сфотографована під кутом: знаходить її чотири кути на темнішому столі й малює прямокутником справжніх пропорцій (фокусна відстань за кутами, метод Чжана–Хе) |
| `PageCleaner` | фото → чорний текст на білому: оцінює яскравість паперу (максимум поблизу, згладжений), ділить на неї і бінаризує за Otsu |
| `Dewarper` | рядки, вигнуті біля корінця книги: знаходить рядки, підганяє зсув параболою по смугах стовпців і малює сторінку назад; зміна лишається, лише якщо рядки стали рівнішими |

`PageFinder`, `PageCleaner` і `Dewarper` не залежать від Android і
тестуються на комп'ютері як звичайні класи Java.

---

## 7. Файли даних

`datafiles/` (шлях задає `CF_DATADIR`):

| Файли | Для чого |
|---|---|
| `rec1*.dat`, `rec2*.dat` | таблиці подій EVN за групами мов (`rus`, `cen` — центральноєвропейські, `blt` — балтійські, `tur`, `r&e` — рос.+англ., `n` — північні) |
| `rec3*.dat` | еталони R35 (растр 3×5) |
| `rec4*.dat` | маски MSK (`r&e`, `mtr` — матричний принтер, `cour` — Courier) |
| `rec6`–`rec9<мова>.dat` | словники й мовні таблиці RLING для кожної мови (`rec6ukr.dat`…) |

Інших файлів із цього каталогу рушій не відкриває. Файли `dc*`, `cube*`, `pln*`, `vit*`, які
лишилися від модулів, відсутніх у цій збірці, з `datafiles/` прибрано.

---

## 8. Тести та інструменти

| Файл | Що робить |
|---|---|
| `tests/regress.sh` | регресійний тест: читає сторінки з `tests/data` в усіх форматах і порівнює з `tests/expected` (451 перевірка) |
| `tests/apitest.cpp` | тест API PUMA без програми |
| `tests/unlv/` | точність на наборі UNLV, також з поверненими й нахиленими сторінками (`--distort`) |
| `tests/make_images.py`, `make_inputs.py` | готують тестові сторінки й файли різних форматів |
| `tests/check_encoding.py` | перевіряє, що всі джерела в UTF-8 |
| `tests/pymupdf_check.sh` | читання PDF через PyMuPDF |
| `tools/*.py` | скрипти механічного переносу коду, яким старий C переведено на C++17: `knr_to_ansi.py`, `rename_cxx_keywords.py`, `drop_dead.py`, `constify_*.py`, `type_cpage_api.py` та інші. Для роботи з кодом зараз не потрібні; лишені як запис того, як змінювали код |

---

## 9. Де що змінювати

| Завдання | Місце |
|---|---|
| новий формат вхідного файлу | `rdoc/src/readers.cpp` (новий нащадок `ImageFile`, вибір в `ImageFile::Open`) |
| новий формат результату | `rdoc` (писати `rdoc::Document`) і таблиця `formatlist` у CLI |
| параметр командного рядка | `cuneiform-cli.cpp`: `print_usage`, розбір у `main` |
| поворот, нахил, вибір мови | `cuneiform-cli.cpp` (`normalizeGeometry`, `detectLanguage`), `rdoc/src/geometry.cpp` |
| бінаризація | `rimage` (`kronrod/grey-wnd.cpp`, `DezaBinarizer`); на Android — `PageCleaner` |
| поділ на блоки й колонки | `rblock` (`lt*.cpp`), `rmarker` |
| поділ на рядки | `rselstr` |
| помилки в окремих літерах | `rstr` (`diff*.cpp`, `stic_*.cpp`, `accents.cpp`) і розпізнавачі `leo`, `evn32`, `msk`, `r35`, `dif` |
| словник, нова мова | `rling`, `datafiles/rec6–9`, таблиці мов у `rreccom/alphabet.cpp`, `rstr/rcm.cpp`, у CLI (`langlist`) |
| абзаци, таблиці в документі | `rfrmt`, `rdoc/src/cells_write.cpp` |
| обробка фото на Android | `Pages`, `PageFinder`, `PageCleaner`, `Dewarper` |

---

## Додаток: старі назви класів

Внутрішні класи модулів перейменовано на зрозуміліші назви (функції
інтерфейсів модулів, як-от `CIMAGE_…` чи `CPAGE_…`, не змінювались).
Відповідність для тих, хто знає старий код:

| Стара назва | Нова назва | Модуль |
|---|---|---|
| `CTCControl` | `StorageManager` | cfio |
| `CTCGlobalFile` | `DiskFileRecord` | cfio |
| `CTCGlobalHeader` | `EntryHeader` | cfio |
| `CTCFileHeader` | `FileEntry` | cfio |
| `CTCFileList` | `FileEntryList` | cfio |
| `CTCMemoryHeader` | `MemoryEntry` | cfio |
| `CTCMemoryList` | `MemoryEntryList` | cfio |
| `CTCStorageHeader` | `StorageEntry` | cfio |
| `CTCStorageList` | `StorageEntryList` | cfio |
| `CTCStorageContents` | `StorageContents` | cfio |
| `CTIControl` | `ImageStore` | cimage |
| `CTIImageList` | `StoredImageList` | cimage |
| `CTIImageHeader` | `StoredImage` | cimage |
| `CTIMask` | `RectangleMask` | cimage |
| `CTIMaskLine` | `RectangleMaskLine` | cimage |
| `CTIMaskLineSegment` | `RectangleMaskSegment` | cimage |
| `CHLine` | `LineContainer` | cline |
| `CLine` | `RuledLine` | cline |
| `CEvent` | `LineEvent` | cline |
| `CInterval` | `EventInterval` | cline |
| `CCutPoint` | `LineCutPoint` | cline |
| `CComponent` | `LineComponent` | cline |
| `PAGE` | `PageRecord` | cpage |
| `BLOCK` | `BlockRecord` | cpage |
| `DATA` | `TypedData` | cpage |
| `BACKUPPAGE` | `PageWithHistory` | cpage |
| `NAMEDATA` | `TypeNameTable` | cpage |
| `CRIControl` | `RasterProcessor` | rimage |
| `CRIBinarizator` | `Binarizer` | rimage |
| `CKronrodBinarizator` | `KronrodBinarizer` | rimage |
| `CDezaBinarizator` | `DezaBinarizer` | rimage |
| `CRInvertor` | `RasterInverter` | rimage |
| `CRRotator` | `RasterRotator` | rimage |
| `CRTurner` | `RasterTurner` | rimage |
| `CRProgressor` | `ProgressReporter` | rimage |
| `CRLControl` | `SpellChecker` | rling |
| `CRLEd` | `EdBuffer` | rling |
| `TeFile` | `TigerFile` | rling |
| `CHstr` | `SpecialString` | rselstr |
| `CLhstr` | `SpecialStringList` | rselstr |
| `CPrepHstr` | `SpecialStringDraft` | rselstr |
| `CLPrepHstr` | `SpecialStringDraftList` | rselstr |
| `TBambuk` | `EntryListTable` | lns32 |
| `THugeBambuk` | `HugeEntryListTable` | lns32 |
| `TSegBambuk` | `RowSegmentTable` | lns32 |
| `TRasterBambuk` | `RasterSegmentTable` | lns32 |
| `TLinesBambuk` | `LineTable` | lns32 |
| `THVSegBambuk` | `HVSegmentTable` | lns32 |
| `TPuanso` | `LineMoments` | lns32 |
| `CRomBabble` | `BubbleBlock` | lns32 |
| `TFltBuf` | `FilterBuffer` | lns32 |
| `TXYDim` | `XYSize` | lns32 |
| `TigerReader` | `ImageLineReader` | lns32 |
| `NegList` | `NegativeList` | rneg |
| `CTDIB` | `DibImage` | rdib |
