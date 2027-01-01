/* shell.cpp - the app's dealings with the unit's HMI: where on the screen it may draw, and when. Also what goes between the QML
 * and the rest: the texts to show, and the button for the full screen.
 *
 * From aaayd's Homebrew and Android Auto+, where it runs in cars. The sequence follows sls13n's sensus-sdk.
 *
 * Built with ihu/toolchain.py and no Qt headers, so the object that receives Qt signals has its meta-object written out by hand
 * below (what moc would generate for a class with fourteen slots). */
#include "view.h"

/* ---- meta-object of Shell ------------------------------------------------ */

static const struct {
  QByteArrayData data[16];
  char chars[126];
} shell_strings = {
  { /* offset = where the text starts, counted from its own entry */
    { -1, 5, 0, 16 * 16 - 0 * 16 + 0 },      /* 0 "Shell" */
    { -1, 6, 0, 16 * 16 - 1 * 16 + 6 },      /* 1 "onWill" */
    { -1, 0, 0, 16 * 16 - 2 * 16 + 13 },      /* 2 "" */
    { -1, 5, 0, 16 * 16 - 3 * 16 + 14 },      /* 3 "onDid" */
    { -1, 7, 0, 16 * 16 - 4 * 16 + 20 },      /* 4 "onFrame" */
    { -1, 6, 0, 16 * 16 - 5 * 16 + 28 },      /* 5 "onFull" */
    { -1, 6, 0, 16 * 16 - 6 * 16 + 35 },      /* 6 "onBack" */
    { -1, 7, 0, 16 * 16 - 7 * 16 + 42 },      /* 7 "onForth" */
    { -1, 6, 0, 16 * 16 - 8 * 16 + 50 },      /* 8 "onHide" */
    { -1, 9, 0, 16 * 16 - 9 * 16 + 57 },      /* 9 "onSmaller" */
    { -1, 8, 0, 16 * 16 - 10 * 16 + 67 },      /* 10 "onBigger" */
    { -1, 8, 0, 16 * 16 - 11 * 16 + 76 },      /* 11 "onParked" */
    { -1, 7, 0, 16 * 16 - 12 * 16 + 85 },      /* 12 "onLater" */
    { -1, 8, 0, 16 * 16 - 13 * 16 + 93 },      /* 13 "onSooner" */
    { -1, 10, 0, 16 * 16 - 14 * 16 + 102 },      /* 14 "onAllLater" */
    { -1, 11, 0, 16 * 16 - 15 * 16 + 113 },      /* 15 "onAllSooner" */
  },
  "Shell\0onWill\0\0onDid\0onFrame\0onFull\0onBack\0onForth\0onHide\0onSmaller\0onBigger\0onParked\0onLater\0onSooner\0onAllLater\0onAllSooner\0"
};

static const unsigned shell_data[] = {
  7,        /* revision */
  0,        /* class name */
  0, 0,     /* class info */
  14, 14,    /* methods: count, offset */
  0, 0,     /* properties */
  0, 0,     /* enums */
  0, 0,     /* constructors */
  0,        /* flags */
  0,        /* signal count */
  /* slots: name, argc, parameters, tag, flags (public slot) */
  1, 0, 84, 2, 0x0a,
  3, 0, 85, 2, 0x0a,
  4, 0, 86, 2, 0x0a,
  5, 0, 87, 2, 0x0a,
  6, 0, 88, 2, 0x0a,
  7, 0, 89, 2, 0x0a,
  8, 0, 90, 2, 0x0a,
  9, 0, 91, 2, 0x0a,
  10, 0, 92, 2, 0x0a,
  11, 0, 93, 2, 0x0a,
  12, 0, 94, 2, 0x0a,
  13, 0, 95, 2, 0x0a,
  14, 0, 96, 2, 0x0a,
  15, 0, 97, 2, 0x0a,
  /* parameters: return type only (QMetaType::Void) */
  43, 43, 43, 43, 43, 43, 43, 43, 43, 43, 43, 43, 43, 43,
  0
};

class Shell;
static void shell_static_metacall(QObject *o, QMetaObject::Call c, int id, void **a);
static QMetaObject shell_meta = { { 0 /* QObject's, set at start */, &shell_strings, shell_data, shell_static_metacall, 0, 0 } };

/* ---- the collapsed tile ----------------------------------------------------------- */

/* What the home screen shows while the app's tile is collapsed, or another app is in it, is what the app itself
 * registers: a name and a picture (QIVIBuiltInSystemUI::registerAppDescriptions). The manifest's icons are for the
 * menu. The unit draws the last description over the open app too, so there it has to be empty. (As in sls13n's
 * sensus-capture, MIT licence, whose tile shows both on a car.)
 * The three strings are passed as addresses, and the function called destroys them. Each text has room for 63 bytes. */
typedef void (*register_fn)(void *ui, void *name, void *spoken, void *picture, int slider, unsigned, unsigned, unsigned, int);
static register_fn register_app;
static wchar_t tile_picture[320];

static void put_text(void *at, const wchar_t *s) { new (at) QString(QString::fromWCharArray((const ushort_t *)s, (int)ihu_wcslen(s))); }

static void describe(QIVIBuiltInSystemUI *ui, bool collapsed)
{
  void *text[3];
  if (!register_app) return;
  put_text(&text[0], collapsed ? L"Singsus" : L"");
  put_text(&text[1], L"");
  put_text(&text[2], collapsed ? tile_picture : L"");
  register_app(ui, &text[0], &text[1], &text[2], 0, 0, 0, 0, 0);
  LOG("[view] tile: %s", collapsed ? "name and picture given" : "cleared, the app is open");
}

/* ---- the handshake --------------------------------------------------------------- */

class Shell : public QObject {
public:
  QQuickView *const view;

  Shell(QQuickView *v, QIVIBuiltInSystemUI *ui)
    : QObject(0), view(v), sysui(ui), timer(0), ticks(0),
      changing(false), allowed(false), loaded(false),
      frames(0), blank(0), described(0), beat(0), last()
  {
  }

  const QMetaObject *metaObject() const override { return &shell_meta; }
  void *qt_metacast(const char *wanted) override
  {
    return wanted && str_eq(wanted, "Shell") ? this : QObject::qt_metacast(wanted);
  }
  int qt_metacall(QMetaObject::Call c, int id, void **a) override
  {
    id = QObject::qt_metacall(c, id, a);
    if (id < 0) return id;
    if (c == QMetaObject::InvokeMetaMethod) {
      if (id < 10) shell_static_metacall(this, c, id, a);
      id -= 10;
    }
    return id;
  }

  /* The unit wants to move the app, or a swipe to another pane has begun. It is told to go on, and the window stays: a pane whose
   * window goes away now is black for as long as the finger is down. What came of it is known in onDid. */
  void onWill()
  {
    LOG("[view] notifyWillSetWidgetState");
    changing = true;
    described = 0;                                     /* given anew after every change, as the unit may have shown another app */
    watch();
    sysui->reportWillSetWidgetStateCompleted(QIVIBuiltInSystemUI::PausingResultNoCapture);
  }

  /* the change is done: take the new place and report at once */
  void onDid()
  {
    LOG("[view] notifyDidSetWidgetState");
    changing = false;
    applyLayout();
    sysui->reportDidSetWidgetStateCompleted(QIVIBuiltInSystemUI::DrawingResultFirstDrawCompleted);
    watch();
  }

  void onFrame() { if (!frames++) LOG("[view] first frame drawn"); }

  void onFull() { if (sysui) { LOG("[view] full screen asked for"); sysui->requestFullScreenView(); } }

  /* the QML is there: show the window if the unit already gave the app its place */
  void start()
  {
    loaded = true;
    showSettings();
    beat = startTimer(100, Qt::CoarseTimer);
    if (!sysui) {                                      /* no way to ask the unit: just show it */
      last.x = 10; last.y = 56; last.width = 748; last.height = 856; last.layoutState = 4;
      place();
      render(true);
      return;
    }
    applyLayout();
    watch();
  }

  void showSettings() { put("hideSong", g_settings.hide); put("parkedOnly", g_settings.parked); put("textSize", g_settings.size); put("allDelay", g_settings.delay); view->quickWindow()->update(); }

  /* The window covers the whole screen and stays there; the app moves inside it (qml/main.qml). */
  void applyLayout()
  {
    if (!sysui) return;
    SystemUI_LayoutInfo l = sysui->getWidgetAttribute();
    int now = l.layoutState == 2 ? 1 : 2;
    if (described != now) { described = now; describe(sysui, now == 1); }
    if (changing && l.layoutState != 3 && l.layoutState != 4) return;      /* on its way out: as it is until onDid */
    if (l.x != last.x || l.y != last.y || l.width != last.width || l.height != last.height || l.secondaryY != last.secondaryY || l.layoutState != last.layoutState) {
      last = l;
      LOG("[view] layout x=%d y=%d w=%d h=%d free from %d,%d state=%u", l.x, l.y, l.width, l.height, l.secondaryX, l.secondaryY, l.layoutState);
      if (l.width > 0 && l.height > 0) place();
    }
    render(l.layoutState == 3 || l.layoutState == 4);    /* on the home screen, full screen */
  }

protected:
  /* right after a change the unit may not have settled the place yet: ask again for six seconds */
  void timerEvent(QTimerEvent *e) override
  {
    if (e->timerId() == beat) { onBeat(); return; }
    applyLayout();                                       /* full screen is only asked for by the user: onFull */
    /* two seconds on the screen without a frame: taking the window away and bringing it back gets Qt to draw */
    if (allowed && !frames && ++blank % 8 == 0) {
      LOG("[view] no frame drawn yet: the window is shown again");
      view->window()->hide();
      view->window()->show();
      view->window()->requestActivate();
      if (blank < 40) ticks = 24;
    }
    if (--ticks <= 0 && timer) { killTimer(timer); timer = 0; LOG("[view] settled: state %u, %u frames drawn", last.layoutState, frames); }
  }

private:
  void put(const char *name, const int v)
  {
    if (QObject *page = reinterpret_cast<QObject *>(view->rootObject())) page->setProperty(name, QVariant(v));
  }

  void put(const char *name, const char *text)
  {
    static u16 w[TEXT_SIZE + 2];
    int n = utf16_of(w, TEXT_SIZE + 2, text);
    if (QObject *page = reinterpret_cast<QObject *>(view->rootObject())) page->setProperty(name, QVariant(QString::fromWCharArray((const ushort_t *)w, n)));
  }

  /* in the small place a banner of the unit covers the upper part; there is a button for the full screen, which is the user's to ask for */
  void place()
  {
    int top = last.layoutState == 3 && last.secondaryY > last.y && last.secondaryY < last.y + last.height - 100 ? last.secondaryY : last.y;
    put("safeX", last.x); put("safeY", last.y); put("safeWidth", last.width); put("safeHeight", last.height); put("freeY", top); put("small", last.layoutState == 3);
    view->quickWindow()->update();
  }

  /* ten times a second */
  void onBeat()
  {
    static playing p, a;
    static song s;
    static char before[1700], t[1700];
    permit_beat();                                     /* also while hidden: the lyrics may be on their way */
    if (!allowed) return;
    watcher_tell(0, &p); watcher_tell(1, &a);
    song_tell(&s);
    static const char *const WATCH[] = { "looking", "not running", "other software than IHU 3.2", "cannot be read", "ready" };
    static const char *const FROM[] = { "", "CarPlay", "Android Auto" };
    static const char *const LYRICS[] = { "Play a song over CarPlay or Android Auto", "Looking for the lyrics...", "", "No synced lyrics for this song", "Instrumental", "The lyrics cannot be fetched right now. Trying again." };
    put("title", s.title); put("artist", s.artist);
    bool held = g_settings.parked && car_moving && s.from;      /* the song goes on, so the lyrics are at the right place afterwards */
    put("message", held ? "The lyrics show only while parked" : LYRICS[s.lyrics]);
    put("line0", s.line[0]); put("line1", s.line[1]); put("line2", s.line[2]); put("line3", s.line[3]);
    put("delay", s.delay);
    int n = fmt(t, sizeof t, "%s%s%d:%02d", FROM[s.from], s.on ? "  " : "  paused  ", s.at / 60000, s.at / 1000 % 60);
    if (s.length) fmt(t + n, sizeof t - n, " / %d:%02d", s.length / 60000, s.length / 1000 % 60);
    else if (s.counted) fmt(t + n, sizeof t - n, " since it began");
    put("time", s.from ? t : "");
    fmt(t, sizeof t, "CarPlay: %s, %u updates of the time. Android Auto: %s", WATCH[p.watch], p.updates, WATCH[a.watch]);
    put("details", t);
    fmt(t, sizeof t, "%s|%d|%d|%s|%s", s.title, s.delay, held ? -1 : s.lyrics, s.line[1], s.line[2]);
    if (!str_eq(t, before)) { str_copy(before, sizeof before, t); view->quickWindow()->update(); }
  }

  void watch()
  {
    ticks = 24;
    if (!timer) timer = startTimer(250, Qt::CoarseTimer);
  }

  void render(bool on)
  {
    if (on == allowed || (on && !loaded)) return;
    allowed = on;
    LOG("[view] window %s", on ? "shown" : "hidden");
    if (!on) {
      view->window()->hide();
      return;
    }
    view->window()->show();
    view->window()->requestActivate();
  }

  QIVIBuiltInSystemUI *sysui;
  int timer, ticks;
  bool changing, allowed, loaded;
  unsigned frames, blank;
  int described, beat;                                 /* described: what the tile was given last. 0 nothing yet, 1 name and picture, 2 cleared */
  SystemUI_LayoutInfo last;
};

static void shell_static_metacall(QObject *o, QMetaObject::Call c, int id, void **)
{
  Shell *s = static_cast<Shell *>(o);
  if (c != QMetaObject::InvokeMetaMethod) return;
  if (id == 0) s->onWill();
  else if (id == 1) s->onDid();
  else if (id == 2) s->onFrame();
  else if (id == 3) s->onFull();
  else if (id == 4) song_shift(-1);
  else if (id == 5) song_shift(1);
  else if (id == 6) settings_hide();
  else if (id == 7) settings_size(-1);
  else if (id == 8) settings_size(1);
  else if (id == 9) settings_parked();
  else if (id == 10) song_delay(1);
  else if (id == 11) song_delay(-1);
  else if (id == 12) settings_delay(1);
  else if (id == 13) settings_delay(-1);
  if (id > 5) s->showSettings();
}

static bool link_signal(QObject *sender, const char *signal, QObject *receiver, const char *slot, const char *what, Qt::ConnectionType how = Qt::AutoConnection)
{
  /* "2" and "1" are what Qt's SIGNAL() and SLOT() macros put in front */
  QMetaObject::Connection c = QObject::connect(sender, signal, receiver, slot, how);
  LOG("[view] connect %s: %s", what, c.d_ptr ? "ok" : "FAILED");
  return c.d_ptr != 0;
}

/* ---- IVIExtension.dll, loaded while running ------------------------------------------ */

struct LateImport { void **slot; const char *name; };
extern "C" LateImport late_IVIExtension[];                /* made by ihu/toolchain.py from qt.imports */

static bool load_ivi()
{
  HANDLE m = LoadLibraryW(L"IVIExtension.dll");
  if (!m) { LOG("[view] IVIExtension.dll cannot be loaded, error %u", GetLastError()); return false; }
  for (LateImport *f = late_IVIExtension; f->slot; f++) {
    wchar_t w[200];
    int i = 0;
    for (; f->name[i] && i < 199; i++) w[i] = (wchar_t)f->name[i];
    w[i] = 0;
    *f->slot = GetProcAddressW(m, w);
    if (!*f->slot) { LOG("[view] IVIExtension.dll has no %S", w); return false; }
  }
  register_app = (register_fn)GetProcAddressW(m, L"?registerAppDescriptions@QIVIBuiltInSystemUI@@QAAXVQString@@00W4SliderType@1@III_N@Z");
  if (!register_app) LOG("[view] IVIExtension.dll cannot register a name for the tile");
  wsprintfW(tile_picture, L"%sapp\\tile_icon.png", g_base);
  LOG("[view] IVIExtension.dll loaded");
  return true;
}

/* ---- setting it up ------------------------------------------------------------------- */

Shell *shell_start(QQuickView *view)
{
  QIVIBuiltInSystemUI *sysui = load_ivi() ? new (ihu_alloc(1024)) QIVIBuiltInSystemUI() : 0;
  shell_meta.d.superdata = qobject_meta_import;
  Shell *shell = new (ihu_alloc(sizeof(Shell) + 64)) Shell(view, sysui);
  link_signal(view->object(), "2frameSwapped()", shell, "1onFrame()", "frameSwapped");
  if (sysui) {
    link_signal(sysui->object(), "2notifyWillSetWidgetState()", shell, "1onWill()", "notifyWillSetWidgetState");
    link_signal(sysui->object(), "2notifyDidSetWidgetState()", shell, "1onDid()", "notifyDidSetWidgetState");
    SystemUI_StartUpInfo st = sysui->requestGetStartUpInformation();
    LOG("[view] start-up info: resume=%u category=%u audio=%u", st.isResume, st.appCategory, st.audioPriority);
    sysui->requestSwitchImageOperationOnTile(true);
  }
  return shell;
}

void shell_qml_loaded(Shell *shell)
{
  QObject *root = reinterpret_cast<QObject *>(shell->view->rootObject());
  if (root) {
    link_signal(root, "2full()", shell, "1onFull()", "full");
    link_signal(root, "2back()", shell, "1onBack()", "back");
    link_signal(root, "2forth()", shell, "1onForth()", "forth");
    link_signal(root, "2hide()", shell, "1onHide()", "hide");
    link_signal(root, "2smaller()", shell, "1onSmaller()", "smaller");
    link_signal(root, "2bigger()", shell, "1onBigger()", "bigger");
    link_signal(root, "2parked()", shell, "1onParked()", "parked");
    link_signal(root, "2later()", shell, "1onLater()", "later");
    link_signal(root, "2sooner()", shell, "1onSooner()", "sooner");
    link_signal(root, "2allLater()", shell, "1onAllLater()", "allLater");
    link_signal(root, "2allSooner()", shell, "1onAllSooner()", "allSooner");
  }
  else LOG("[view] the QML did not load");
  shell->start();
}
