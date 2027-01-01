#pragma once

#include <libintl.h>

#define _(text) gettext(text)

enum class LanguagePreference
{
    Spanish,
    English
};

void I18N_Init();

LanguagePreference I18N_GetLanguagePreference();
void I18N_SetLanguagePreference(LanguagePreference pref);
