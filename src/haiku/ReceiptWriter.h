/*
 * Copyright 2026, Andrea Bernardi.
 * Copyright 2026, SkeiWallet contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef RECEIPT_WRITER_H
#define RECEIPT_WRITER_H


#include <String.h>

#include <set>
#include <string>

#include "WalletModels.h"


// Receipt files: a short text per completed transaction, with attributes
// that Tracker shows as columns and finds with queries ("SKEI:amount <
// -10", "SKEI:counterpart == *shop*"). Opening one shows the transaction
// in SkeiWallet.
extern const char* kReceiptMimeType;

extern const char* kReceiptAttrWhen;
	// B_TIME_TYPE: when the transaction happened
extern const char* kReceiptAttrAmount;
	// B_DOUBLE_TYPE: what reached or left the wallet, negative when it left
extern const char* kReceiptAttrCurrency;
extern const char* kReceiptAttrType;
	// the type in the user's language: "Payment"
extern const char* kReceiptAttrCounterpart;
	// the merchant, the bank account or the exchange
extern const char* kReceiptAttrDescription;
extern const char* kReceiptAttrTransaction;
	// wallet-core's transaction id


class ReceiptWriter {
public:
								ReceiptWriter();

			// Where the receipts go; created when the first one is
			// written, readable only by the user.
			void				SetFolder(const BString& folder);
			const BString&		Folder() const { return fFolder; }

			// Writes the receipt unless the folder already has one for
			// this transaction (by its id, whatever the file is called).
			status_t			Write(const TransactionSummary& transaction,
									bool* _written = NULL);

			// The MIME type of the receipts, with its Tracker columns and
			// SkeiWallet to open them; left alone if already installed.
	static	status_t			InstallType();

private:
			status_t			_Prepare();

private:
			BString				fFolder;
			bool				fPrepared;
			std::set<std::string> fKnownIds;
				// transactions the folder has a receipt for
};


#endif	// RECEIPT_WRITER_H
