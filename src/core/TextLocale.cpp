/*
 * Copyright 2026, Andrea Bernardi.
 * Copyright 2026, SkeiWallet contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "TextLocale.h"


static const TextLocale sBuiltInLocale;
static const TextLocale* sLocale = &sBuiltInLocale;


TextLocale::~TextLocale()
{
}


const char*
TextLocale::Translate(const char* text, const char* /*context*/) const
{
	return text;
}


std::string
TextLocale::DecimalSeparator() const
{
	return ".";
}


std::string
TextLocale::GroupSeparator() const
{
	return std::string();
}


std::string
TextLocale::FormatDateTime(time_t time) const
{
	if (time <= 0)
		return std::string();
	struct tm local;
	if (localtime_r(&time, &local) == NULL)
		return std::string();
	char text[32];
	if (strftime(text, sizeof(text), "%Y-%m-%d %H:%M", &local) == 0)
		return std::string();
	return text;
}


void
SetTextLocale(const TextLocale* locale)
{
	sLocale = locale != NULL ? locale : &sBuiltInLocale;
}


const TextLocale&
CurrentTextLocale()
{
	return *sLocale;
}
