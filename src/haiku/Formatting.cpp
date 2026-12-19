/*
 * Copyright 2026, Andrea Bernardi.
 * Copyright 2026, SkeiWallet contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "Formatting.h"

#include <Catalog.h>
#include <DateTimeFormat.h>
#include <LocaleRoster.h>
#include <NumberFormat.h>

#include "TextLocale.h"
#include "WalletText.h"


namespace {


// Translations from the application's catalog, separators and dates from
// the user's locale preferences, read at each call as before.
class HaikuTextLocale : public TextLocale {
public:
	virtual const char* Translate(const char* text, const char* context) const
	{
		return BLocaleRoster::Default()->GetCatalog()->GetString(text,
			context);
	}

	virtual std::string DecimalSeparator() const
	{
		BNumberFormat numberFormat;
		return numberFormat.GetSeparator(B_DECIMAL_SEPARATOR).String();
	}

	virtual std::string GroupSeparator() const
	{
		BNumberFormat numberFormat;
		return numberFormat.GetSeparator(B_GROUPING_SEPARATOR).String();
	}

	virtual std::string FormatDateTime(time_t time) const
	{
		BString text;
		if (time <= 0)
			return std::string();
		BDateTimeFormat format;
		format.Format(text, time, B_MEDIUM_DATE_FORMAT, B_SHORT_TIME_FORMAT);
		return text.String();
	}
};


HaikuTextLocale sHaikuTextLocale;


BString
ToBString(const std::string& text)
{
	return BString(text.c_str(), text.length());
}


}	// namespace


void
InstallTextLocale()
{
	SetTextLocale(&sHaikuTextLocale);
}


BString
FormatAmount(const Amount& amount)
{
	return ToBString(WalletText::FormatAmount(amount));
}


BString
FormatAmountNumber(const Amount& amount, int32 minDecimals)
{
	return ToBString(WalletText::FormatAmountNumber(amount, minDecimals));
}


bool
ParseAmountInput(const char* text, const std::string& currency,
	Amount& _amount)
{
	return WalletText::ParseAmountInput(text != NULL ? text : "", currency,
		_amount);
}


BString
AmountInputText(const std::string& amount)
{
	return ToBString(WalletText::AmountInputText(amount));
}


BString
AmountInputExample()
{
	return ToBString(WalletText::AmountInputExample());
}


BString
FormatSignedAmount(const Amount& amount, bool incoming)
{
	return ToBString(WalletText::FormatSignedAmount(amount, incoming));
}


BString
FormatAmountString(const std::string& text)
{
	return ToBString(WalletText::FormatAmountString(text));
}


BString
FormatAmountField(const JsonValue& value)
{
	return ToBString(WalletText::FormatAmountField(value));
}


BString
FormatDateTime(time_t time)
{
	return ToBString(WalletText::FormatDateTime(time));
}


BString
HostOf(const std::string& url)
{
	return ToBString(WalletText::HostOf(url));
}


BString
TransactionTypeLabel(const std::string& type)
{
	return ToBString(WalletText::TransactionTypeLabel(type));
}


BString
TransactionStateLabel(const TransactionSummary& transaction)
{
	return ToBString(WalletText::TransactionStateLabel(transaction));
}


bool
TransactionNeedsAttention(const TransactionSummary& transaction)
{
	return WalletText::TransactionNeedsAttention(transaction);
}


BString
ErrorExplanation(int64 code)
{
	return ToBString(WalletText::ErrorExplanation(code));
}


BString
TransactionProblemText(const TransactionSummary& transaction)
{
	return ToBString(WalletText::TransactionProblemText(transaction));
}


BString
ErrorDetailsText(const TransactionError& error)
{
	return ToBString(WalletText::ErrorDetailsText(error));
}
