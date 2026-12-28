/* main.cpp - the program of the example, and of every app that has no sources of its own. QtArbiter starts it when the tile is opened.
 *
 * It registers with the unit under the ID on its command line (args.h), shows qml\main.qml with the unit's own Qt 5.1, answers
 * the HMI (shell.cpp) and gets the phone's picture from the core (core/carplay_core.h).
 * The start-up is SPAppstore's, which runs on a car. */
#include "view.h"
#include "args.h"
#include "../../shared/handover.h"
extern "C" { int has_mark(const wchar_t *name); void keep_mark(const wchar_t *name, int on);      /* core/internal.h */
  HANDLE thread_start(const char *name, DWORD (*fn)(void *), void *arg, DWORD stack, int priority); void *dll_function(HANDLE dll, const char *name); HANDLE dll_load(const char *name); }
#include "../../shared/removal.h"
int view_removes, view_refused;

void operator delete(void *) noexcept {}                 /* nothing here is ever freed */
void operator delete(void *, unsigned int) noexcept {}

extern "C" { wchar_t g_base[260], g_data[300]; }
static const core_app app = { g_data, L"VYCarPlay-logs" };

int view_told_to_leave(void) { return vy_told_to_leave(); }

/* The map on the driver display is on from the first start. After that it is as the user, or the core after a bad end, has left it. */
static void map_at_first(void)
{
  if (has_mark(L"vy-map-set")) return;
  keep_mark(L"vy-map-set", 1);
  dim_map(30);
  LOG("[view] first start: the map on the driver display is on");
}

static QString qs(const wchar_t *s) { return QString::fromWCharArray((const ushort_t *)s, (int)ihu_wcslen(s)); }
static void on_qt_message(QtMsgType type, const QMessageLogContext &, const QString &text) { LOG("[qt %d] %S", (int)type, (const wchar_t *)text.utf16()); }

extern "C" int ihu_main(void)
{
  static prog_args args;
  wchar_t dir[260], path[320], qdir[300];
  int n = (int)GetModuleFileNameW(0, dir, 260);
  while (n > 0 && dir[n - 1] != L'\\') n--;
  dir[n] = 0;                                              /* ...<PackageID>/app/ */
  int b = n - 1;
  while (b > 0 && dir[b - 1] != L'\\') b--;
  for (int i = 0; i < b; i++) g_base[i] = dir[i];
  wsprintfW(path, L"%sdata", g_base);
  CreateDirectoryW(path, 0);
  wsprintfW(g_data, L"%sdata\\", g_base);
  core_start(&app);
  args_get(&args);
  LOG("[view] " APP_NAME " " APP_VERSION " in %S, %d arguments: %S; ihu_main at %x", dir, args.argc - 1, ihu_cmdline ? ihu_cmdline : L"(none)", (unsigned)ihu_main);

  wsprintfW(qdir, L"%sqml", dir);
  wsprintfW(path, L"%s\\main.qml", qdir);

  if (!vy_take_over(L"CarPlay", L"AA")) { LOGE("[view] VY-AA has not left: not started"); log_sync(); return 0; }
  view_refused = vy_was_refused(g_data);
  carplay_start();                                         /* before Qt, which takes up to ten seconds while the unit starts: the iPhone may connect meanwhile */

  map_at_first();

  /* Qt objects live for the whole process: allocated generously, never freed */
  qInstallMessageHandler(on_qt_message);
  new (ihu_alloc(1024)) QGuiApplication(args.argc, args.argv, 0x050100);
  QQuickView *view = new (ihu_alloc(1024)) QQuickView(0);
  LOG("[view] Qt is up");
  view->setResizeMode(QQuickView::SizeRootObjectToView);
  {                                                        /* the whole screen, see-through, as the unit composes apps */
    QSurfaceFormat f = view->window()->requestedFormat();
    if (!shell_plain()) f.setSamples(8);                   /* as in SPAppstore and Doom, whose windows are known to come up. Without it there is much less to draw */
    view->window()->setFormat(f);
    view->window()->resize(768, 1024);
    view->quickWindow()->setColor(QColor(Qt::transparent));
    view->quickWindow()->setClearBeforeRendering(true);
  }

  ViewShell *shell = shell_start(view);
  view->setSource(QUrl::fromLocalFile(qs(path)));
  shell_qml_loaded(shell);
  LOG("[view] entering the event loop");
  int rc = QGuiApplication::exec();
  carplay_end();
  if (view_removes) vy_remove(L"0x000000E7", g_data);
  LOG("[view] exit %d", rc);
  log_sync();                                          /* the decoders are closed by now; this is for the log only */
  return rc;
}
