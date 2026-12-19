/*
 * Copyright 2026, Andrea Bernardi.
 * Copyright 2026, SkeiWallet contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef WALLET_TEXT_H
#define WALLET_TEXT_H


#include <time.h>

#include <string>

#include "Amount.h"
#include "CoreDefs.h"
#include "WalletModels.h"


class JsonValue;


// The texts the user reads about amounts, transactions and errors, shared
// by every user interface. Numbers, dates and translations follow the
// installed TextLocale.
namespace WalletText {


// "1.234,50 EUR" with the separators of the user's locale.
std::string FormatAmount(const Amount& amount);
// The number alone, with at least minDecimals decimals: "1.234,5".
std::string FormatAmountNumber(const Amount& amount, int32 minDecimals = 2);
// As FormatAmount(), with "+" for incoming and "−" for outgoing money.
std::string FormatSignedAmount(const Amount& amount, bool incoming);
// Formats a wallet-core AmountString, or returns it unchanged if invalid.
std::string FormatAmountString(const std::string& text);
std::string FormatAmountField(const JsonValue& value);
// Reads an amount typed by the user in the locale's notation ("1.234,50"
// in Italian); false unless it is a positive number with at most eight
// decimals and its grouping separators, if any, sit between groups of
// three digits.
bool ParseAmountInput(const std::string& text, const std::string& currency,
	Amount& _amount);
// The number of an AmountString as the user would type it ("1,5" in
// Italian), to fill in an amount field; empty if invalid.
std::string AmountInputText(const std::string& amount);
// "12.50" or "12,50": an amount as the user types it, for error messages.
std::string AmountInputExample();

std::string FormatDateTime(time_t time);

// "exchange.demo.taler.net" from "https://exchange.demo.taler.net/".
std::string HostOf(const std::string& url);

std::string TransactionTypeLabel(const std::string& type);
std::string TransactionStateLabel(const TransactionSummary& transaction);
// The transaction waits for something the user has to do.
bool TransactionNeedsAttention(const TransactionSummary& transaction);

// One sentence in everyday language for a wallet-core error code; the
// technical hint is shown apart, as details.
std::string ErrorExplanation(int64 code);
// What went wrong with a transaction and what happens next, in everyday
// language (see TransactionSummary::Problem()).
std::string TransactionProblemText(const TransactionSummary& transaction);
// The technical side of an error, for those who need to report it: the
// codes, the server's answer and its message, one per line.
std::string ErrorDetailsText(const TransactionError& error);


}	// namespace WalletText


#endif	// WALLET_TEXT_H
