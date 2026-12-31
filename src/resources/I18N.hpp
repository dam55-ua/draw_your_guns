#pragma once

#include <libintl.h>

#define _(text) gettext(text)

void I18N_Init();
