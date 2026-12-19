/*
 * Copyright 2026, Andrea Bernardi.
 * Copyright 2026, SkeiWallet contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef TEXT_LOCALE_H
#define TEXT_LOCALE_H


#include <time.h>

#include <string>


// What the portable core needs from the platform to write text for the
// user: translations, number separators and dates. Each user interface
// installs its own with SetTextLocale(); without one, texts stay in
// English, numbers use "." and dates read "2026-12-19 14:05".
class TextLocale {
public:
	virtual						~TextLocale();

	// The translation of text, a string literal, in the given context; the
	// result must stay valid until the next call from the same thread.
	virtual	const char*			Translate(const char* text,
									const char* context) const;
	virtual	std::string			DecimalSeparator() const;
	// Empty when the locale does not group digits.
	virtual	std::string			GroupSeparator() const;
	// A date with its time, in a short form; empty for time <= 0.
	virtual	std::string			FormatDateTime(time_t time) const;
};


// locale must outlive its use; NULL puts back the built-in one. Call it
// before other threads use the core.
void SetTextLocale(const TextLocale* locale);
const TextLocale& CurrentTextLocale();


// Marks a user-visible string of the core. Define SKEI_TRANSLATION_CONTEXT
// first. When Haiku collects catalog keys (make catkeys), the string is
// seen as a B_TRANSLATE_CONTEXT() of that context.
#ifdef B_COLLECTING_CATKEYS
#	include <Catalog.h>
#	define SKEI_TRANSLATE(text) \
		B_TRANSLATE_CONTEXT(text, SKEI_TRANSLATION_CONTEXT)
#else
#	define SKEI_TRANSLATE(text) \
		CurrentTextLocale().Translate(text, SKEI_TRANSLATION_CONTEXT)
#endif


#endif	// TEXT_LOCALE_H
