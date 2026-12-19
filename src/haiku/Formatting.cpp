/*
 * Copyright 2026, Andrea Bernardi.
 * Copyright 2026, SkeiWallet contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "Formatting.h"

#include <Catalog.h>
#include <DateTimeFormat.h>
#include <NumberFormat.h>

#include "JsonValue.h"
#include "WalletClient.h"


#undef B_TRANSLATION_CONTEXT
#define B_TRANSLATION_CONTEXT "Formatting"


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


static void
InsertGroupSeparators(BString& integerPart, const BString& separator)
{
	if (separator.IsEmpty())
		return;
	for (int32 position = integerPart.Length() - 3; position > 0;
			position -= 3) {
		integerPart.Insert(separator, position);
	}
}


BString
FormatAmount(const Amount& amount)
{
	BString text(FormatAmountNumber(amount));
	text << " " << amount.Currency().c_str();
	return text;
}


BString
FormatAmountNumber(const Amount& amount, int32 minDecimals)
{
	BNumberFormat numberFormat;
	BString decimalSeparator = numberFormat.GetSeparator(B_DECIMAL_SEPARATOR);
	BString groupSeparator = numberFormat.GetSeparator(B_GROUPING_SEPARATOR);
	if (decimalSeparator.IsEmpty())
		decimalSeparator = ".";

	// FormatNumber() takes a single byte; the locale's separators may be
	// longer (e.g. a narrow no-break space), so split and rebuild.
	BString number(amount.FormatNumber(minDecimals, '.').c_str());
	BString integerPart;
	BString fractionPart;
	int32 point = number.FindFirst('.');
	if (point < 0)
		integerPart = number;
	else {
		number.CopyInto(integerPart, 0, point);
		number.CopyInto(fractionPart, point + 1, number.Length() - point - 1);
	}
	InsertGroupSeparators(integerPart, groupSeparator);

	BString text(integerPart);
	if (!fractionPart.IsEmpty())
		text << decimalSeparator << fractionPart;
	return text;
}


bool
ParseAmountInput(const char* text, const std::string& currency,
	Amount& _amount)
{
	BNumberFormat numberFormat;
	BString decimalSeparator = numberFormat.GetSeparator(B_DECIMAL_SEPARATOR);
	BString groupSeparator = numberFormat.GetSeparator(B_GROUPING_SEPARATOR);
	// "12,5" in English or "1.5" in Italian is refused rather than read
	// as 125 or 15
	std::string number;
	if (!NormalizeAmountInput(text, decimalSeparator.String(),
			groupSeparator.String(), number)) {
		return false;
	}

	Amount amount;
	if (!Amount::Parse(currency + ":" + number, amount)
		|| amount.IsZero())
		return false;
	_amount = amount;
	return true;
}


BString
AmountInputText(const std::string& amount)
{
	Amount parsed;
	if (!Amount::Parse(amount, parsed))
		return BString();

	BNumberFormat numberFormat;
	BString decimalSeparator = numberFormat.GetSeparator(B_DECIMAL_SEPARATOR);
	BString text(parsed.FormatNumber(0).c_str());
	if (!decimalSeparator.IsEmpty())
		text.ReplaceAll(".", decimalSeparator.String());
	return text;
}


BString
AmountInputExample()
{
	BNumberFormat numberFormat;
	BString decimalSeparator = numberFormat.GetSeparator(B_DECIMAL_SEPARATOR);
	if (decimalSeparator.IsEmpty())
		decimalSeparator = ".";
	BString text("12");
	text << decimalSeparator << "50";
	return text;
}


BString
FormatSignedAmount(const Amount& amount, bool incoming)
{
	BString text(incoming ? "+" : kMinusSign);
	if (amount.IsZero())
		text = "";
	text << FormatAmount(amount);
	return text;
}


BString
FormatAmountString(const std::string& text)
{
	Amount amount;
	if (!Amount::Parse(text, amount))
		return BString(text.c_str());
	return FormatAmount(amount);
}


BString
FormatAmountField(const JsonValue& value)
{
	return FormatAmountString(value.AsString());
}


BString
FormatDateTime(time_t time)
{
	BString text;
	if (time <= 0)
		return text;
	BDateTimeFormat format;
	format.Format(text, time, B_MEDIUM_DATE_FORMAT, B_SHORT_TIME_FORMAT);
	return text;
}


BString
HostOf(const std::string& url)
{
	BString host(url.c_str());
	int32 scheme = host.FindFirst("://");
	if (scheme >= 0)
		host.Remove(0, scheme + 3);
	int32 slash = host.FindFirst('/');
	if (slash >= 0)
		host.Truncate(slash);
	return host;
}


BString
TransactionTypeLabel(const std::string& type)
{
	if (type == "withdrawal" || type == "internal-withdrawal")
		return B_TRANSLATE("Withdrawal");
	if (type == "payment")
		return B_TRANSLATE("Payment");
	if (type == "refund")
		return B_TRANSLATE("Refund");
	if (type == "refresh")
		return B_TRANSLATE("Coin renewal");
	if (type == "deposit")
		return B_TRANSLATE("Bank transfer");
	if (type == "peer-push-debit")
		return B_TRANSLATE("Money sent");
	if (type == "peer-push-credit")
		return B_TRANSLATE("Money received");
	if (type == "peer-pull-debit")
		return B_TRANSLATE("Request paid");
	if (type == "peer-pull-credit")
		return B_TRANSLATE("Money requested");
	if (type == "recoup")
		return B_TRANSLATE("Recovery");
	if (type == "denom-loss")
		return B_TRANSLATE("Expired coins");
	return BString(type.c_str());
}


BString
TransactionStateLabel(const TransactionSummary& transaction)
{
	const std::string& major = transaction.stateMajor;
	const std::string& minor = transaction.stateMinor;
	if (major == "done")
		return B_TRANSLATE("Completed");
	if (major == "pending" || major == "finalizing") {
		if (minor == "kyc-auth")
			return B_TRANSLATE("Confirm bank account");
		if (minor == "kyc-init")
			return B_TRANSLATE("Asking the exchange");
		if (minor == "kyc-hard-limit")
			return B_TRANSLATE("Above the exchange's limit");
		if (IsIdentityCheckState(minor))
			return B_TRANSLATE("Identity check required");
		if (minor == "bank-confirm-transfer")
			return B_TRANSLATE("Confirm at your bank");
		if (minor == "exchange-wait-reserve")
			return B_TRANSLATE("Waiting for the bank transfer");
		if (transaction.type == "peer-push-debit" && minor == "ready")
			return B_TRANSLATE("Waiting for the recipient");
		if (transaction.type == "peer-pull-credit" && minor == "ready")
			return B_TRANSLATE("Waiting for the payer");
		if (transaction.lastError.IsSet())
			return B_TRANSLATE("Trying again after an error");
		return B_TRANSLATE("In progress");
	}
	if (major == "dialog")
		return B_TRANSLATE("Awaiting your confirmation");
	if (major == "aborting")
		return B_TRANSLATE("Cancelling");
	if (major == "aborted")
		return B_TRANSLATE("Cancelled");
	if (major == "failed")
		return B_TRANSLATE("Failed");
	if (major == "expired")
		return B_TRANSLATE("Expired");
	if (major == "suspended" || major == "suspended-finalizing"
		|| major == "suspended-aborting") {
		return B_TRANSLATE("Suspended");
	}
	return BString(major.c_str());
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


BString
ErrorExplanation(int64 code)
{
	switch (code) {
		case kTransportErrorCode:
			return B_TRANSLATE("SkeiWallet lost the connection to the wallet "
				"service.");
		case kErrorNetworkError:
		case kErrorUnexpectedRequestError:
			return B_TRANSLATE("The server could not be reached. Check your "
				"internet connection and try again.");
		case kErrorRequestTimeout:
			return B_TRANSLATE("The server did not answer in time. Check "
				"your internet connection and try again.");
		case kErrorUnexpectedException:
			return B_TRANSLATE("Something went wrong inside the wallet.");
		case kErrorDenominationsInsufficient:
			return B_TRANSLATE("The exchange has no coins for this amount at "
				"the moment.");
		case kErrorWithdrawalAbortedByBank:
			return B_TRANSLATE("The bank cancelled the withdrawal.");
		case kErrorMerchantServerError:
			return B_TRANSLATE("The merchant's server reported an error.");
		case kErrorExchangeUnavailable:
			return B_TRANSLATE("The exchange cannot be reached at the "
				"moment.");
		case kErrorPeerPullPurseGone:
		case kErrorPeerPushPurseGone:
			return B_TRANSLATE("The link is no longer valid: it was already "
				"used, or it expired.");
		case kErrorOrderGone:
			return B_TRANSLATE("The merchant no longer has this order.");
		case kErrorKycLimitExceeded:
			return B_TRANSLATE("The amount is above what the exchange allows "
				"without an identity check.");
		case kErrorHttpRequestThrottled:
			return B_TRANSLATE("The server is busy. Please try again in a few "
				"minutes.");
		case kErrorReceivedMalformedResponse:
			return B_TRANSLATE("The server sent an answer that could not be "
				"understood. Please try again later.");
		case kErrorExchangeProtocolVersionIncompatible:
			return B_TRANSLATE("The installed wallet service is not "
				"compatible with this exchange. Please update the wallet "
				"service.");
		case kOperationUnknownErrorCode:
			return B_TRANSLATE("The installed wallet service does not support "
				"this operation. Please update the wallet service.");
		case kErrorOrderAlreadyClaimed:
			return B_TRANSLATE("This order has already been taken by another "
				"wallet.");
		case kErrorDepositInsufficientBalance:
		case kErrorPeerPushInsufficientBalance:
		case kErrorPeerPullInsufficientBalance:
			return B_TRANSLATE("The balance in this wallet is not sufficient "
				"for this operation.");
		default:
			return B_TRANSLATE("The operation could not be completed.");
	}
}


BString
TransactionProblemText(const TransactionSummary& transaction)
{
	const TransactionError* problem = transaction.Problem();
	if (problem == NULL)
		return BString();

	// the server answered, with an error: not a connection problem
	int64 code = problem->MainCode();
	BString text(problem->httpStatus != 0 && (code == kErrorNetworkError
			|| code == kErrorUnexpectedRequestError)
		? BString(B_TRANSLATE("The server answered with an error."))
		: ErrorExplanation(code));
	const std::string& major = transaction.stateMajor;
	if (problem != &transaction.lastError)
		return text;
	if (major == "suspended" || major == "suspended-aborting"
		|| major == "suspended-finalizing") {
		text << " " << B_TRANSLATE("The transaction is suspended: Resume "
			"makes the wallet try again.");
	} else if (major == "pending" || major == "aborting"
		|| major == "finalizing") {
		text << " " << B_TRANSLATE("The wallet keeps trying by itself.");
	}
	return text;
}


BString
ErrorDetailsText(const TransactionError& error)
{
	BString codes;
	codes << error.code;
	if (error.innerCode != 0 && error.innerCode != error.code)
		codes << " / " << error.innerCode;
	if (error.serverCode != 0)
		codes << " / " << error.serverCode;
	BString text(B_TRANSLATE("Error code: %codes%"));
	text.ReplaceFirst("%codes%", codes);

	if (error.httpStatus != 0) {
		BString status;
		status << error.httpStatus;
		BString answer(error.requestUrl.empty()
			? B_TRANSLATE("The server answered with HTTP status %status%.")
			: B_TRANSLATE("%host% answered with HTTP status %status%."));
		answer.ReplaceFirst("%status%", status);
		answer.ReplaceFirst("%host%", HostOf(error.requestUrl));
		text << "\n" << answer;
	}

	// the most specific message: the server's, then wallet-core's
	const std::string& hint = !error.serverHint.empty() ? error.serverHint
		: !error.innerHint.empty() ? error.innerHint : error.hint;
	if (!hint.empty())
		text << "\n" << hint.c_str();
	if (error.when > 0) {
		BString when(B_TRANSLATE("Last attempt: %date%"));
		when.ReplaceFirst("%date%",
			FormatDateTime(static_cast<time_t>(error.when)));
		text << "\n" << when;
	}
	return text;
}
