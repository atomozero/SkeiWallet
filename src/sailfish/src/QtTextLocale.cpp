/*
 * Copyright 2026, Andrea Bernardi.
 * Copyright 2026, SkeiWallet contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "QtTextLocale.h"

#include <QByteArray>
#include <QCoreApplication>
#include <QDateTime>
#include <QLocale>
#include <QString>


const char*
QtTextLocale::Translate(const char* text, const char* context) const
{
	// valid until the next call from the same thread, as TextLocale asks
	static thread_local QByteArray translation;
	translation = QCoreApplication::translate(context, text).toUtf8();
	return translation.constData();
}


std::string
QtTextLocale::DecimalSeparator() const
{
	return QString(QLocale().decimalPoint()).toStdString();
}


std::string
QtTextLocale::GroupSeparator() const
{
	QLocale locale;
	if ((locale.numberOptions() & QLocale::OmitGroupSeparator) != 0)
		return std::string();
	return QString(locale.groupSeparator()).toStdString();
}


std::string
QtTextLocale::FormatDateTime(time_t time) const
{
	if (time <= 0)
		return std::string();
	QDateTime dateTime = QDateTime::fromMSecsSinceEpoch(
		static_cast<qint64>(time) * 1000);
	return QLocale().toString(dateTime, QLocale::ShortFormat).toStdString();
}
