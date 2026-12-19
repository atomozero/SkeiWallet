/*
 * Copyright 2026, Andrea Bernardi.
 * Copyright 2026, SkeiWallet contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef RECEIPTS_H
#define RECEIPTS_H


#include <string>

#include "WalletModels.h"


// Receipts: one file per completed transaction, so that the history can
// be searched outside the wallet. The application writes the file and its
// attributes; this part decides which transactions get one and how the
// files are named.


// Completed transactions where money arrived or left: not refreshes and
// the like, which only exchange coins.
bool WantsReceipt(const TransactionSummary& transaction);

// Text that came from a merchant or a user, made safe as part of a file
// name: no "/", control characters or leading dots, spaces collapsed, at
// most maxBytes bytes without cutting a UTF-8 character. May be empty.
std::string SafeFileNamePart(const std::string& text, size_t maxBytes);

// Who the money went to or came from: the merchant, the description, the
// bank account or the exchange's host. May be empty.
std::string ReceiptCounterpart(const TransactionSummary& transaction);

// "2026-12-10 14.32 Payment – Demo shop (7KQ2DA)", in local time. The
// end comes from the transaction id, so a transaction always gets the
// same name and two never share one. typeLabel is the translated type.
std::string ReceiptFileName(const TransactionSummary& transaction,
	const std::string& typeLabel);

// The amount that reached or left the wallet as a number, negative when
// it left: precise enough to sort and compare, not to add up.
double ReceiptValue(const TransactionSummary& transaction);


#endif	// RECEIPTS_H
