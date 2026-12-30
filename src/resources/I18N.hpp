#pragma once

#include <libintl.h>

#ifndef _
#define _(String) gettext(String)
#endif

namespace I18N
{
    void Init();
}