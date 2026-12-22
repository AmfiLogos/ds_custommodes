#pragma once
#include "dsl_sdk.h"

/* Units Laboratory Debug Spawner (fights/tf_debug.c):
 * Docks a native yellow Debug Beetle square icon button into the top-right FactionManagementStaticUI bar
 * and enables the configurable toggle hotkey (F8 / F9 / Backquote) strictly inside Units Laboratory test
 * worlds (7e57f167-xxxx-0xxx-... GUID marker). Completely dormant on the Title screen and in regular worlds. */
int  tf_debug_init(const DSLHost *host, DSLPlugin *self);
int  tf_debug_enabled(void);
void tf_debug_set_enabled(int on);
void tf_debug_on_change(void (*cb)(int on));
