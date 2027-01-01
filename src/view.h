/* view.h - what the C++ files of the app share */
#pragma once
#include "qt_min.h"
#include "unit.h"
#include "watcher.h"
#include "song.h"
#include "settings.h"

void permit_start();                                 /* permit.cpp, on the window's thread */
void permit_beat();
void permit_stop();

inline void *operator new(unsigned int, void *p) { return p; }

extern const QMetaObject *const qobject_meta_import __asm__("__imp_?staticMetaObject@QObject@@2UQMetaObject@@B");
extern "C" wchar_t g_base[260];                      /* the package folder, "\\HDD3\\Qt\\0x000000E9\\" */

/* shell.cpp */
class Shell;
Shell *shell_start(QQuickView *view);          /* before the QML is loaded */
void shell_qml_loaded(Shell *shell);           /* after it */
