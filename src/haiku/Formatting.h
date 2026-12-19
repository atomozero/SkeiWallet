/*
 * Copyright 2026, Andrea Bernardi.
 * Copyright 2026, SkeiWallet contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef FORMATTING_H
#define FORMATTING_H


#include <String.h>

#include <string>

#include "Amount.h"
#include "CoreDefs.h"
#include "WalletModels.h"


class JsonValue;


// The user-visible texts of the core (WalletText.h) as BStrings, with
// Haiku's catalogs and locale preferences. Call InstallTextLocale() once,
// when the application starts.
void InstallTextLocale();

// "1.234,50 EUR" with the separators of the user's locale.
BString FormatAmount(const Amount& amount);
// The number alone, with at least minDecimals decimals: "1.234,5".
BString FormatAmountNumber(const Amount& amount, int32 minDecimals = 2);
// As FormatAmount(), with "+" for incoming and "−" for outgoing money.
BString FormatSignedAmount(const Amount& amount, bool incoming);
// Formats a wallet-core AmountString, or returns it unchanged if invalid.
BString FormatAmountString(const std::string& text);
BString FormatAmountField(const JsonValue& value);
// Reads an amount typed by the user in the locale's notation ("1.234,50"
// in Italian); false unless it is a positive number with at most eight
// decimals and its grouping separators, if any, sit between groups of
// three digits.
bool ParseAmountInput(const char* text, const std::string& currency,
	Amount& _amount);
// The number of an AmountString as the user would type it ("1,5" in
// Italian), to fill in an amount field; empty if invalid.
BString AmountInputText(const std::string& amount);
// "12.50" or "12,50": an amount as the user types it, for error messages.
BString AmountInputExample();

BString FormatDateTime(time_t time);

// "exchange.demo.taler.net" from "https://exchange.demo.taler.net/".
BString HostOf(const std::string& url);

BString TransactionTypeLabel(const std::string& type);
BString TransactionStateLabel(const TransactionSummary& transaction);
// The transaction waits for something the user has to do.
bool TransactionNeedsAttention(const TransactionSummary& transaction);

// One sentence in everyday language for a wallet-core error code; the
// technical hint is shown apart, as details.
BString ErrorExplanation(int64 code);
// What went wrong with a transaction and what happens next, in everyday
// language (see TransactionSummary::Problem()).
BString TransactionProblemText(const TransactionSummary& transaction);
// The technical side of an error, for those who need to report it: the
// codes, the server's answer and its message.
BString ErrorDetailsText(const TransactionError& error);


#endif	// FORMATTING_H
