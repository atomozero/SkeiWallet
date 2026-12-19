/*
 * Copyright 2026, Andrea Bernardi.
 * Copyright 2026, SkeiWallet contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "WalletText.h"

#include <stdio.h>

#include "JsonValue.h"
#include "TextLocale.h"
#include "WalletClient.h"


// the context of these strings in the translation catalogs
#define SKEI_TRANSLATION_CONTEXT "Formatting"


namespace WalletText {


static const char* const kMinusSign = "\xE2\x88\x92";
	// U+2212 MINUS SIGN: as wide as "+", unlike the hyphen

// TalerErrorCode values with a dedicated explanation (taler-error-codes.ts)
static const int64 kErrorExchangeProtocolVersionIncompatible = 7000;
static const int64 kErrorUnexpectedException = 7001;
static const int64 kErrorReceivedMalformedResponse = 7002;
static const int64 kErrorNetworkError = 7003;
static const int64 kErrorHttpRequestThrottled = 7004;
static const int64 kErrorUnexpectedRequestError = 7005;
	// also what a failed DNS lookup or refused connection ends up as
static const int64 kErrorDenominationsInsufficient = 7006;
static const int64 kErrorWithdrawalAbortedByBank = 7012;
static const int64 kErrorRequestTimeout = 7013;
static const int64 kErrorOrderAlreadyClaimed = 7014;
static const int64 kErrorMerchantServerError = 7022;
static const int64 kErrorExchangeUnavailable = 7032;
static const int64 kErrorPeerPullPurseGone = 7041;
static const int64 kErrorOrderGone = 7044;
static const int64 kErrorKycLimitExceeded = 7054;
static const int64 kErrorPeerPushPurseGone = 7058;
static const int64 kErrorDepositInsufficientBalance = 7026;
static const int64 kErrorPeerPushInsufficientBalance = 7027;
static const int64 kErrorPeerPullInsufficientBalance = 7028;


static std::string
NumberText(int64 number)
{
	char text[32];
	snprintf(text, sizeof(text), "%lld", static_cast<long long>(number));
	return text;
}


static void
ReplaceFirst(std::string& text, const char* placeholder,
	const std::string& value)
{
	std::string::size_type position = text.find(placeholder);
	if (position != std::string::npos)
		text.replace(position, std::string(placeholder).length(), value);
}


static void
InsertGroupSeparators(std::string& integerPart, const std::string& separator)
{
	if (separator.empty())
		return;
	for (int64 position = static_cast<int64>(integerPart.length()) - 3;
			position > 0; position -= 3) {
		integerPart.insert(static_cast<std::string::size_type>(position),
			separator);
	}
}


static std::string
DecimalSeparator()
{
	std::string separator = CurrentTextLocale().DecimalSeparator();
	return separator.empty() ? std::string(".") : separator;
}


std::string
FormatAmount(const Amount& amount)
{
	return FormatAmountNumber(amount) + " " + amount.Currency();
}


std::string
FormatAmountNumber(const Amount& amount, int32 minDecimals)
{
	// FormatNumber() takes a single byte; the locale's separators may be
	// longer (e.g. a narrow no-break space), so split and rebuild.
	std::string number = amount.FormatNumber(minDecimals, '.');
	std::string integerPart = number;
	std::string fractionPart;
	std::string::size_type point = number.find('.');
	if (point != std::string::npos) {
		integerPart = number.substr(0, point);
		fractionPart = number.substr(point + 1);
	}
	InsertGroupSeparators(integerPart, CurrentTextLocale().GroupSeparator());

	std::string text = integerPart;
	if (!fractionPart.empty())
		text += DecimalSeparator() + fractionPart;
	return text;
}


std::string
FormatSignedAmount(const Amount& amount, bool incoming)
{
	std::string sign = incoming ? "+" : kMinusSign;
	if (amount.IsZero())
		sign.clear();
	return sign + FormatAmount(amount);
}


std::string
FormatAmountString(const std::string& text)
{
	Amount amount;
	if (!Amount::Parse(text, amount))
		return text;
	return FormatAmount(amount);
}


std::string
FormatAmountField(const JsonValue& value)
{
	return FormatAmountString(value.AsString());
}


bool
ParseAmountInput(const std::string& text, const std::string& currency,
	Amount& _amount)
{
	const TextLocale& locale = CurrentTextLocale();
	// "12,5" in English or "1.5" in Italian is refused rather than read
	// as 125 or 15
	std::string number;
	if (!NormalizeAmountInput(text, locale.DecimalSeparator(),
			locale.GroupSeparator(), number)) {
		return false;
	}

	Amount amount;
	if (!Amount::Parse(currency + ":" + number, amount) || amount.IsZero())
		return false;
	_amount = amount;
	return true;
}


std::string
AmountInputText(const std::string& amount)
{
	Amount parsed;
	if (!Amount::Parse(amount, parsed))
		return std::string();

	std::string text = parsed.FormatNumber(0);
	std::string::size_type point = text.find('.');
	if (point != std::string::npos)
		text.replace(point, 1, DecimalSeparator());
	return text;
}


std::string
AmountInputExample()
{
	return "12" + DecimalSeparator() + "50";
}


std::string
FormatDateTime(time_t time)
{
	if (time <= 0)
		return std::string();
	return CurrentTextLocale().FormatDateTime(time);
}


std::string
HostOf(const std::string& url)
{
	std::string host = url;
	std::string::size_type scheme = host.find("://");
	if (scheme != std::string::npos)
		host.erase(0, scheme + 3);
	std::string::size_type slash = host.find('/');
	if (slash != std::string::npos)
		host.erase(slash);
	return host;
}


std::string
TransactionTypeLabel(const std::string& type)
{
	if (type == "withdrawal" || type == "internal-withdrawal")
		return SKEI_TRANSLATE("Withdrawal");
	if (type == "payment")
		return SKEI_TRANSLATE("Payment");
	if (type == "refund")
		return SKEI_TRANSLATE("Refund");
	if (type == "refresh")
		return SKEI_TRANSLATE("Coin renewal");
	if (type == "deposit")
		return SKEI_TRANSLATE("Bank transfer");
	if (type == "peer-push-debit")
		return SKEI_TRANSLATE("Money sent");
	if (type == "peer-push-credit")
		return SKEI_TRANSLATE("Money received");
	if (type == "peer-pull-debit")
		return SKEI_TRANSLATE("Request paid");
	if (type == "peer-pull-credit")
		return SKEI_TRANSLATE("Money requested");
	if (type == "recoup")
		return SKEI_TRANSLATE("Recovery");
	if (type == "denom-loss")
		return SKEI_TRANSLATE("Expired coins");
	return type;
}


std::string
TransactionStateLabel(const TransactionSummary& transaction)
{
	const std::string& major = transaction.stateMajor;
	const std::string& minor = transaction.stateMinor;
	if (major == "done")
		return SKEI_TRANSLATE("Completed");
	if (major == "pending" || major == "finalizing") {
		if (minor == "kyc-auth")
			return SKEI_TRANSLATE("Confirm bank account");
		if (minor == "kyc-init")
			return SKEI_TRANSLATE("Asking the exchange");
		if (minor == "kyc-hard-limit")
			return SKEI_TRANSLATE("Above the exchange's limit");
		if (IsIdentityCheckState(minor))
			return SKEI_TRANSLATE("Identity check required");
		if (minor == "bank-confirm-transfer")
			return SKEI_TRANSLATE("Confirm at your bank");
		if (minor == "exchange-wait-reserve")
			return SKEI_TRANSLATE("Waiting for the bank transfer");
		if (transaction.type == "peer-push-debit" && minor == "ready")
			return SKEI_TRANSLATE("Waiting for the recipient");
		if (transaction.type == "peer-pull-credit" && minor == "ready")
			return SKEI_TRANSLATE("Waiting for the payer");
		if (transaction.lastError.IsSet())
			return SKEI_TRANSLATE("Trying again after an error");
		return SKEI_TRANSLATE("In progress");
	}
	if (major == "dialog")
		return SKEI_TRANSLATE("Awaiting your confirmation");
	if (major == "aborting")
		return SKEI_TRANSLATE("Cancelling");
	if (major == "aborted")
		return SKEI_TRANSLATE("Cancelled");
	if (major == "failed")
		return SKEI_TRANSLATE("Failed");
	if (major == "expired")
		return SKEI_TRANSLATE("Expired");
	if (major == "suspended" || major == "suspended-finalizing"
		|| major == "suspended-aborting") {
		return SKEI_TRANSLATE("Suspended");
	}
	return major;
}


bool
TransactionNeedsAttention(const TransactionSummary& transaction)
{
	const std::string& major = transaction.stateMajor;
	const std::string& minor = transaction.stateMinor;
	// the user has to act: confirm, prove who they are, or make the bank
	// transfer of a manual withdrawal ("kyc-init": wallet-core is still
	// asking the exchange what it needs)
	return major == "dialog"
		|| (IsIdentityCheckState(minor) && minor != "kyc-init")
		|| minor == "bank-confirm-transfer"
		|| (minor == "exchange-wait-reserve"
			&& !transaction.transfer.payto.empty());
}


std::string
ErrorExplanation(int64 code)
{
	switch (code) {
		case kTransportErrorCode:
			return SKEI_TRANSLATE("SkeiWallet lost the connection to the "
				"wallet service.");
		case kErrorNetworkError:
		case kErrorUnexpectedRequestError:
			return SKEI_TRANSLATE("The server could not be reached. Check "
				"your internet connection and try again.");
		case kErrorRequestTimeout:
			return SKEI_TRANSLATE("The server did not answer in time. Check "
				"your internet connection and try again.");
		case kErrorUnexpectedException:
			return SKEI_TRANSLATE("Something went wrong inside the wallet.");
		case kErrorDenominationsInsufficient:
			return SKEI_TRANSLATE("The exchange has no coins for this amount "
				"at the moment.");
		case kErrorWithdrawalAbortedByBank:
			return SKEI_TRANSLATE("The bank cancelled the withdrawal.");
		case kErrorMerchantServerError:
			return SKEI_TRANSLATE("The merchant's server reported an error.");
		case kErrorExchangeUnavailable:
			return SKEI_TRANSLATE("The exchange cannot be reached at the "
				"moment.");
		case kErrorPeerPullPurseGone:
		case kErrorPeerPushPurseGone:
			return SKEI_TRANSLATE("The link is no longer valid: it was "
				"already used, or it expired.");
		case kErrorOrderGone:
			return SKEI_TRANSLATE("The merchant no longer has this order.");
		case kErrorKycLimitExceeded:
			return SKEI_TRANSLATE("The amount is above what the exchange "
				"allows without an identity check.");
		case kErrorHttpRequestThrottled:
			return SKEI_TRANSLATE("The server is busy. Please try again in a "
				"few minutes.");
		case kErrorReceivedMalformedResponse:
			return SKEI_TRANSLATE("The server sent an answer that could not "
				"be understood. Please try again later.");
		case kErrorExchangeProtocolVersionIncompatible:
			return SKEI_TRANSLATE("The installed wallet service is not "
				"compatible with this exchange. Please update the wallet "
				"service.");
		case kOperationUnknownErrorCode:
			return SKEI_TRANSLATE("The installed wallet service does not "
				"support this operation. Please update the wallet service.");
		case kErrorOrderAlreadyClaimed:
			return SKEI_TRANSLATE("This order has already been taken by "
				"another wallet.");
		case kErrorDepositInsufficientBalance:
		case kErrorPeerPushInsufficientBalance:
		case kErrorPeerPullInsufficientBalance:
			return SKEI_TRANSLATE("The balance in this wallet is not "
				"sufficient for this operation.");
		default:
			return SKEI_TRANSLATE("The operation could not be completed.");
	}
}


std::string
TransactionProblemText(const TransactionSummary& transaction)
{
	const TransactionError* problem = transaction.Problem();
	if (problem == NULL)
		return std::string();

	// the server answered, with an error: not a connection problem
	int64 code = problem->MainCode();
	std::string text = problem->httpStatus != 0
			&& (code == kErrorNetworkError
				|| code == kErrorUnexpectedRequestError)
		? std::string(SKEI_TRANSLATE("The server answered with an error."))
		: ErrorExplanation(code);
	const std::string& major = transaction.stateMajor;
	if (problem != &transaction.lastError)
		return text;
	if (major == "suspended" || major == "suspended-aborting"
		|| major == "suspended-finalizing") {
		text += " ";
		text += SKEI_TRANSLATE("The transaction is suspended: Resume makes "
			"the wallet try again.");
	} else if (major == "pending" || major == "aborting"
		|| major == "finalizing") {
		text += " ";
		text += SKEI_TRANSLATE("The wallet keeps trying by itself.");
	}
	return text;
}


std::string
ErrorDetailsText(const TransactionError& error)
{
	std::string codes = NumberText(error.code);
	if (error.innerCode != 0 && error.innerCode != error.code)
		codes += " / " + NumberText(error.innerCode);
	if (error.serverCode != 0)
		codes += " / " + NumberText(error.serverCode);
	std::string text = SKEI_TRANSLATE("Error code: %codes%");
	ReplaceFirst(text, "%codes%", codes);

	if (error.httpStatus != 0) {
		std::string answer = error.requestUrl.empty()
			? SKEI_TRANSLATE("The server answered with HTTP status %status%.")
			: SKEI_TRANSLATE("%host% answered with HTTP status %status%.");
		ReplaceFirst(answer, "%status%", NumberText(error.httpStatus));
		ReplaceFirst(answer, "%host%", HostOf(error.requestUrl));
		text += "\n" + answer;
	}

	// the most specific message: the server's, then wallet-core's
	const std::string& hint = !error.serverHint.empty() ? error.serverHint
		: !error.innerHint.empty() ? error.innerHint : error.hint;
	if (!hint.empty())
		text += "\n" + hint;
	if (error.when > 0) {
		std::string when = SKEI_TRANSLATE("Last attempt: %date%");
		ReplaceFirst(when, "%date%",
			FormatDateTime(static_cast<time_t>(error.when)));
		text += "\n" + when;
	}
	return text;
}


}	// namespace WalletText
