/*
 * Copyright 2026, Andrea Bernardi.
 * Copyright 2026, SkeiWallet contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "Receipts.h"

#include <time.h>

#include "Payto.h"


static const size_t kMaxCounterpartBytes = 64;
static const size_t kIdSuffixLength = 6;


bool
WantsReceipt(const TransactionSummary& transaction)
{
	if (transaction.stateMajor != "done")
		return false;
	const std::string& type = transaction.type;
	if (type == "refresh" || type == "recoup" || type == "denom-loss"
		|| type == "internal-withdrawal") {
		return false;
	}
	return !transaction.amountEffective.IsZero()
		|| !transaction.amountRaw.IsZero();
}


// The length of the UTF-8 character that starts with this byte, 0 for a
// continuation byte.
static size_t
CharacterLength(unsigned char byte)
{
	if (byte < 0x80)
		return 1;
	if ((byte & 0xe0) == 0xc0)
		return 2;
	if ((byte & 0xf0) == 0xe0)
		return 3;
	if ((byte & 0xf8) == 0xf0)
		return 4;
	return 0;
}


std::string
SafeFileNamePart(const std::string& text, size_t maxBytes)
{
	std::string result;
	bool space = false;
	size_t i = 0;
	while (i < text.size()) {
		unsigned char byte = static_cast<unsigned char>(text[i]);
		size_t length = CharacterLength(byte);
		if (length == 0 || i + length > text.size()) {
			// broken UTF-8: leave the byte out
			i++;
			continue;
		}
		bool valid = true;
		for (size_t k = 1; k < length; k++) {
			if ((static_cast<unsigned char>(text[i + k]) & 0xc0) != 0x80)
				valid = false;
		}
		if (!valid) {
			i++;
			continue;
		}

		if (length == 1 && (byte < 0x20 || byte == 0x7f || byte == '/'
				|| byte == ' ' || byte == '\\')) {
			space = !result.empty();
			i++;
			continue;
		}
		if (result.empty() && byte == '.') {
			i++;
			continue;
		}

		size_t needed = length + (space ? 1 : 0);
		if (result.size() + needed > maxBytes)
			break;
		if (space)
			result += ' ';
		space = false;
		result.append(text, i, length);
		i += length;
	}
	return result;
}


static std::string
HostOfUrl(const std::string& url)
{
	size_t start = url.find("://");
	start = start == std::string::npos ? 0 : start + 3;
	size_t end = url.find('/', start);
	return url.substr(start, end == std::string::npos
		? std::string::npos : end - start);
}


std::string
ReceiptCounterpart(const TransactionSummary& transaction)
{
	std::string who;
	if (!transaction.merchant.empty())
		who = transaction.merchant;
	else if (!transaction.description.empty())
		who = transaction.description;
	else if (!transaction.targetPayto.empty())
		who = PaytoDisplayName(transaction.targetPayto);
	else if (!transaction.exchangeBaseUrl.empty())
		who = HostOfUrl(transaction.exchangeBaseUrl);
	return SafeFileNamePart(who, kMaxCounterpartBytes);
}


std::string
ReceiptFileName(const TransactionSummary& transaction,
	const std::string& typeLabel)
{
	std::string name;
	if (transaction.timestamp > 0) {
		time_t time = static_cast<time_t>(transaction.timestamp);
		struct tm local;
		localtime_r(&time, &local);
		char text[32];
		strftime(text, sizeof(text), "%Y-%m-%d %H.%M", &local);
		name = text;
	}

	std::string label = SafeFileNamePart(typeLabel, kMaxCounterpartBytes);
	std::string who = ReceiptCounterpart(transaction);
	if (!label.empty())
		name += (name.empty() ? "" : " ") + label;
	if (!who.empty())
		name += (name.empty() ? "" : (label.empty() ? " " : " – ")) + who;

	// the id's last characters, which differ between transactions
	std::string id = SafeFileNamePart(transaction.transactionId, 256);
	std::string suffix;
	for (size_t i = id.size(); i > 0 && suffix.size() < kIdSuffixLength;
			i--) {
		char c = id[i - 1];
		if (c == ':')
			break;
		if ((c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z')
			|| (c >= 'a' && c <= 'z')) {
			suffix.insert(suffix.begin(), c);
		}
	}
	if (!suffix.empty())
		name += (name.empty() ? "(" : " (") + suffix + ")";
	if (name.empty())
		name = "receipt";
	return name;
}


double
ReceiptValue(const TransactionSummary& transaction)
{
	const Amount& amount = transaction.amountEffective.IsZero()
		? transaction.amountRaw : transaction.amountEffective;
	double value = static_cast<double>(amount.Value())
		+ static_cast<double>(amount.Fraction()) / Amount::kFractionBase;
	return transaction.incoming ? value : -value;
}
