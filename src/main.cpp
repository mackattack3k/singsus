/* main.cpp - Singsus.exe, started by QtArbiter when the app's tile is opened.
 *
 * It registers with the unit under the ID on its command line (args.h), shows qml\main.qml with the unit's own Qt 5.1, answers the
 * HMI (shell.cpp), and reads what plays on a thread of its own (watcher.c). The start-up is from aaayd's apps, which run in cars. */
#include "delays.h"
#include "view.h"
#include "args.h"

void operator delete(void *) noexcept {}                 /* nothing here is ever freed */
void operator delete(void *, unsigned int) noexcept {}

wchar_t g_base[260];

static QString qs(const wchar_t *s) { return QString::fromWCharArray((const ushort_t *)s, (int)ihu_wcslen(s)); }
static void on_qt_message(QtMsgType type, const QMessageLogContext &, const QString &text) { LOG("[qt %d] %S", (int)type, (const wchar_t *)text.utf16()); }

extern "C" int ihu_main(void)
{
  static prog_args args;
  static wchar_t data[300];
  wchar_t dir[260], path[320], qdir[300];
  int n = (int)GetModuleFileNameW(0, dir, 260);
  while (n > 0 && dir[n - 1] != L'\\') n--;
  dir[n] = 0;                                              /* ...0x000000E9\app\ */
  int b = n - 1;
  while (b > 0 && dir[b - 1] != L'\\') b--;
  for (int i = 0; i < b; i++) g_base[i] = dir[i];
  wsprintfW(path, L"%sdata", g_base);
  CreateDirectoryW(path, 0);
  wsprintfW(data, L"%sdata\\", g_base);
  g_data = data;
  log_start(L"view");
  args_get(&args);
  LOG("[view] Singsus " APP_VERSION " in %S, %d arguments; ihu_main at %x", dir, args.argc - 1, (unsigned)ihu_main);
  log_run();
  os_start();
  settings_load();
  delays_load();
  net_start();

  /* Qt objects live for the whole process: allocated generously, never freed */
  qInstallMessageHandler(on_qt_message);
  new (ihu_alloc(1024)) QGuiApplication(args.argc, args.argv, 0x050100);
  QQuickView *view = new (ihu_alloc(1024)) QQuickView(0);
  LOG("[view] Qt is up");
  view->setResizeMode(QQuickView::SizeRootObjectToView);
  {                                                        /* the whole screen, see-through, as the unit composes apps */
    QSurfaceFormat f = view->window()->requestedFormat();
    f.setSamples(8);                                       /* as in aaayd's apps, whose windows are known to come up */
    view->window()->setFormat(f);
    view->window()->resize(768, 1024);
    view->quickWindow()->setColor(QColor(Qt::transparent));
    view->quickWindow()->setClearBeforeRendering(true);
  }
  permit_start();
  watcher_start();
  song_start();
  dump_start();
  car_start();
  Shell *shell = shell_start(view);
  wsprintfW(qdir, L"%sqml", dir);
  wsprintfW(path, L"%s\\main.qml", qdir);
  view->setSource(QUrl::fromLocalFile(qs(path)));
  shell_qml_loaded(shell);
  LOG("[view] entering the event loop");
  int rc = QGuiApplication::exec();
  LOG("[view] exit %d", rc);
  permit_stop();
  log_flush();
  return rc;
}
