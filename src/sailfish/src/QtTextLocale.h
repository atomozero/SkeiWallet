/*
 * Copyright 2026, Andrea Bernardi.
 * Copyright 2026, SkeiWallet contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef QT_TEXT_LOCALE_H
#define QT_TEXT_LOCALE_H


#include "TextLocale.h"


// The core's texts with Qt's translations and the system locale.
class QtTextLocale : public TextLocale {
public:
	virtual	const char*			Translate(const char* text,
									const char* context) const;
	virtual	std::string			DecimalSeparator() const;
	virtual	std::string			GroupSeparator() const;
	virtual	std::string			FormatDateTime(time_t time) const;
};


#endif	// QT_TEXT_LOCALE_H
