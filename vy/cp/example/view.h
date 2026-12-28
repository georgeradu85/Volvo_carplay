/* view.h - what the C++ files of the example share */
#pragma once
#include "qt_min.h"
#include "carplay_core.h"
#include "util.h"

extern "C" wchar_t g_base[260];                      /* the app's folder on the unit, "...\0x000000DC\" */
extern "C" wchar_t g_data[300];                      /* "...\0x000000DC\data\" */

inline void *operator new(unsigned int, void *p) { return p; }

extern const QMetaObject *const qobject_meta_import __asm__("__imp_?staticMetaObject@QObject@@2UQMetaObject@@B");

/* main.cpp */
extern int view_removes, view_refused;               /* the user wants the app off the unit, see shared/removal.h; and the last time the unit has not done it */
int view_told_to_leave(void);                         /* VY-AA has been opened: see shared/handover.h */

/* shell.cpp */
class ViewShell;
ViewShell *shell_start(QQuickView *view);            /* before the QML is loaded */
void shell_qml_loaded(ViewShell *shell);             /* after it */
bool shell_plain();                                  /* before the window is made: whether to try it without anti-aliasing */
