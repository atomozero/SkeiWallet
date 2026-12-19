/*
 * Copyright 2026, Andrea Bernardi.
 * Copyright 2026, SkeiWallet contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "WalletModels.h"

#include <stdio.h>

#include <algorithm>

#include "Payto.h"


static Amount
ParseAmountField(const JsonValue& value)
{
	// stays zero without a currency when the field is missing or malformed
	Amount amount;
	Amount::Parse(value.AsString(), amount);
	return amount;
}


// TalerErrorCode WALLET_PENDING_OPERATION_FAILED: wraps the error of the
// operation in innerError
static const int64 kPendingOperationFailedCode = 7021;
// TalerErrorCode WALLET_TRANSACTION_ABORTED_BY_USER
static const int64 kAbortedByUserCode = 7042;


TransactionError::TransactionError()
	:
	code(0),
	when(0),
	innerCode(0),
	httpStatus(0),
	serverCode(0)
{
}


int64
TransactionError::MainCode() const
{
	if (code == kPendingOperationFailedCode && innerCode != 0)
		return innerCode;
	return code;
}


// Seconds of an AbsoluteTime ({"t_ms"}) or a TalerPreciseTimestamp
// ({"t_s"}); 0 for "never" or a missing value.
static int64
ParseTimeSeconds(const JsonValue& time)
{
	if (time.Get("t_ms").GetType() == JsonValue::kNumber)
		return time.Get("t_ms").AsInt(0) / 1000;
	return time.Get("t_s").AsInt(0);
}


static TransactionError
ParseTransactionError(const JsonValue& error)
{
	TransactionError result;
	if (!error.IsObject())
		return result;

	result.code = error.Get("code").AsInt(0);
	result.hint = error.Get("hint").AsString();
	result.when = ParseTimeSeconds(error.Get("when"));
	result.httpStatus = static_cast<int32>(
		error.Get("httpStatusCode").AsInt(0));
	result.requestUrl = error.Get("requestUrl").AsString();

	// WALLET_PENDING_OPERATION_FAILED: what actually went wrong
	const JsonValue& inner = error.Get("innerError");
	if (inner.IsObject()) {
		result.innerCode = inner.Get("code").AsInt(0);
		result.innerHint = inner.Get("hint").AsString();
		if (result.httpStatus == 0) {
			result.httpStatus = static_cast<int32>(
				inner.Get("httpStatusCode").AsInt(0));
		}
		if (result.requestUrl.empty())
			result.requestUrl = inner.Get("requestUrl").AsString();
	}
	// the server's own error (TalerErrorResponse), if it sent one
	const JsonValue& response = error.Get("errorResponse").IsObject()
		? error.Get("errorResponse") : inner.Get("errorResponse");
	if (response.IsObject()) {
		result.serverCode = response.Get("code").AsInt(0);
		result.serverHint = response.Get("hint").AsString();
	}
	return result;
}


TransactionSummary::TransactionSummary()
	:
	timestamp(0),
	incoming(false),
	expiration(0),
	retryCounter(0),
	nextRetry(0)
{
}


bool
IsIncomingTransactionType(const std::string& type)
{
	return type == "withdrawal" || type == "internal-withdrawal"
		|| type == "refund" || type == "peer-push-credit"
		|| type == "peer-pull-credit" || type == "recoup";
}


bool
IsIdentityCheckState(const std::string& minor)
{
	return minor == "kyc" || minor == "kyc-required" || minor == "kyc-auth"
		|| minor == "kyc-init" || minor == "kyc-hard-limit"
		|| minor == "balance-kyc";
}


bool
ParseBalances(const JsonValue& result, std::vector<Balance>& _balances)
{
	const JsonValue& list = result.Get("balances");
	if (!list.IsArray())
		return false;

	_balances.clear();
	for (size_t i = 0; i < list.Size(); i++) {
		const JsonValue& entry = list.At(i);
		const JsonValue& scope = entry.Get("scopeInfo");

		Balance balance;
		balance.available = ParseAmountField(entry.Get("available"));
		balance.pendingIncoming = ParseAmountField(entry.Get("pendingIncoming"));
		balance.pendingOutgoing = ParseAmountField(entry.Get("pendingOutgoing"));
		balance.currency = scope.Get("currency").AsString();
		if (balance.currency.empty())
			balance.currency = balance.available.Currency();
		balance.scopeType = scope.Get("type").AsString();
		balance.scopeUrl = scope.Get("url").AsString();

		const JsonValue& flags = entry.Get("flags");
		for (size_t j = 0; j < flags.Size(); j++)
			balance.flags.push_back(flags.At(j).AsString());

		_balances.push_back(balance);
	}
	return true;
}


// From a list of WithdrawalExchangeAccountDetails, the usable exchange
// account with the highest priority: its payto URI (with amount and subject
// when the exchange gives them) and the amount to transfer.
static void
PickExchangeAccount(const JsonValue& accounts, BankTransfer& transfer)
{
	const JsonValue* best = NULL;
	for (size_t i = 0; i < accounts.Size(); i++) {
		const JsonValue& account = accounts.At(i);
		if (account.Get("status").AsString() != "ok")
			continue;
		if (best == NULL || account.Get("priority").AsInt(0)
				> best->Get("priority").AsInt(0)) {
			best = &account;
		}
	}

	if (best != NULL) {
		transfer.payto = best->Get("paytoUri").AsString();
		transfer.amount = best->Get("transferAmount").AsString();
		const JsonValue& options = best->Get("transferOptions");
		for (size_t i = 0; i < options.Size(); i++) {
			if (options.At(i).Get("type").AsString() == "payto") {
				transfer.payto = options.At(i).Get("paytoUri").AsString();
				break;
			}
		}
	}
}


// A withdrawal that waits for the user's bank transfer: wallet-core lists
// the exchange's accounts, and since 1.4 the transfer options with the
// subject already in the URI. Older versions have exchangePaytoUris.
static BankTransfer
ParseBankTransfer(const JsonValue& details, const Amount& amountRaw)
{
	BankTransfer transfer;
	if (details.Get("type").AsString() != "manual-transfer")
		return transfer;

	PickExchangeAccount(details.Get("exchangeCreditAccountDetails"), transfer);
	if (transfer.payto.empty() || PaytoParameter(transfer.payto,
			"message").empty()) {
		std::string uri = details.Get("exchangePaytoUris").At(0).AsString();
		if (!uri.empty())
			transfer.payto = uri;
	}
	if (transfer.payto.empty())
		return transfer;

	transfer.receiverName = PaytoParameter(transfer.payto, "receiver-name");
	transfer.subject = PaytoParameter(transfer.payto, "message");
	if (transfer.subject.empty())
		transfer.subject = details.Get("reservePub").AsString();
	if (transfer.amount.empty())
		transfer.amount = PaytoParameter(transfer.payto, "amount");
	if (transfer.amount.empty() && !amountRaw.IsZero())
		transfer.amount = amountRaw.ToString();
	return transfer;
}


// KycAuthTransferInfo: the exchange checks that an account is the user's
// by a tiny transfer from it, whose subject carries the account key.
static BankTransfer
ParseKycAuthTransfer(const JsonValue& info)
{
	BankTransfer transfer;
	if (!info.IsObject())
		return transfer;

	PickExchangeAccount(info.Get("transferOptionsExt"), transfer);
	if (transfer.payto.empty() || PaytoParameter(transfer.payto,
			"message").empty()) {
		// before transferOptionsExt: URIs with amount and subject
		std::string uri = info.Get("creditPaytoUris").At(0).AsString();
		if (!uri.empty())
			transfer.payto = uri;
	}
	if (transfer.payto.empty())
		return transfer;

	transfer.receiverName = PaytoParameter(transfer.payto, "receiver-name");
	transfer.subject = PaytoParameter(transfer.payto, "message");
	if (transfer.subject.empty()) {
		std::string key = info.Get("accountPub").AsString();
		if (!key.empty())
			transfer.subject = "Taler KYC " + key;
	}
	if (transfer.amount.empty())
		transfer.amount = PaytoParameter(transfer.payto, "amount");
	if (transfer.amount.empty())
		transfer.amount = info.Get("amount").AsString();
	transfer.debitPayto = info.Get("debitPaytoUri").AsString();
	return transfer;
}


bool
ParseTransaction(const JsonValue& transaction, TransactionSummary& _summary)
{
	if (!transaction.IsObject())
		return false;

	TransactionSummary summary;
	summary.transactionId = transaction.Get("transactionId").AsString();
	summary.type = transaction.Get("type").AsString();
	if (summary.transactionId.empty() || summary.type.empty())
		return false;

	// TalerPreciseTimestamp: {"t_s": <seconds> | "never", "off_us"?: <n>}
	summary.timestamp = transaction.Get("timestamp").Get("t_s").AsInt(0);

	const JsonValue& state = transaction.Get("txState");
	summary.stateMajor = state.Get("major").AsString();
	summary.stateMinor = state.Get("minor").AsString();

	summary.amountRaw = ParseAmountField(transaction.Get("amountRaw"));
	summary.amountEffective = ParseAmountField(transaction.Get("amountEffective"));
	summary.incoming = IsIncomingTransactionType(summary.type);

	const JsonValue& info = transaction.Get("info");
	summary.exchangeBaseUrl = transaction.Get("exchangeBaseUrl").AsString();
	summary.merchant = info.Get("merchant").Get("name").AsString();
	// payments (OrderShortInfo) and peer transactions (PeerInfoShort) both
	// carry it in info.summary
	summary.description = info.Get("summary").AsString();
	summary.talerUri = transaction.Get("talerUri").AsString();
	summary.targetPayto = transaction.Get("targetPaytoUri").AsString();
	summary.expiration = info.Get("expiration").Get("t_s").AsInt(0);
	summary.transfer = ParseBankTransfer(transaction.Get("withdrawalDetails"),
		summary.amountRaw);
	summary.kycUrl = transaction.Get("kycUrl").AsString();
	summary.kycTransfer = ParseKycAuthTransfer(
		transaction.Get("kycAuthTransferInfo"));
	if (!summary.description.empty()) {
		summary.summary = summary.description;
		if (!summary.merchant.empty())
			summary.summary = summary.merchant + " – " + summary.description;
	} else if (!summary.targetPayto.empty())
		summary.summary = PaytoDisplayName(summary.targetPayto);
	else
		summary.summary = summary.exchangeBaseUrl;

	const JsonValue& actions = transaction.Get("txActions");
	for (size_t i = 0; i < actions.Size(); i++)
		summary.actions.push_back(actions.At(i).AsString());

	summary.lastError = ParseTransactionError(transaction.Get("error"));
	summary.abortReason = ParseTransactionError(transaction.Get("abortReason"));
	summary.failReason = ParseTransactionError(transaction.Get("failReason"));
	const JsonValue& retry = transaction.Get("retryInfo");
	summary.retryCounter = static_cast<int32>(
		retry.Get("retryCounter").AsInt(0));
	summary.nextRetry = ParseTimeSeconds(retry.Get("nextRetry"));

	_summary = summary;
	return true;
}


bool
TransactionSummary::HasAction(const std::string& action) const
{
	for (size_t i = 0; i < actions.size(); i++) {
		if (actions[i] == action)
			return true;
	}
	return false;
}


const TransactionError*
TransactionSummary::Problem() const
{
	const std::string& major = stateMajor;
	if (major == "done")
		return NULL;
	if (major == "failed" && failReason.IsSet())
		return &failReason;
	if ((major == "aborted" || major == "aborting")
		&& abortReason.IsSet() && abortReason.code != kAbortedByUserCode) {
		return &abortReason;
	}
	if (lastError.IsSet())
		return &lastError;
	if (major == "failed" && abortReason.IsSet()
		&& abortReason.code != kAbortedByUserCode) {
		return &abortReason;
	}
	return NULL;
}


bool
ParseTransactions(const JsonValue& result,
	std::vector<TransactionSummary>& _transactions)
{
	const JsonValue& list = result.Get("transactions");
	if (!list.IsArray())
		return false;

	_transactions.clear();
	for (size_t i = 0; i < list.Size(); i++) {
		TransactionSummary summary;
		if (ParseTransaction(list.At(i), summary))
			_transactions.push_back(summary);
	}
	return true;
}


bool
MatchesHistoryFilter(const TransactionSummary& transaction,
	HistoryFilter filter)
{
	switch (filter) {
		case kHistoryIn:
			return transaction.incoming;
		case kHistoryOut:
			return !transaction.incoming;
		case kHistoryUnfinished:
		{
			const std::string& major = transaction.stateMajor;
			return major != "done" && major != "failed" && major != "aborted"
				&& major != "expired" && major != "deleted";
		}
		case kHistoryAll:
		default:
			return true;
	}
}


PaymentChoice::PaymentChoice()
	:
	index(0),
	tokensRequested(0),
	tokensAvailable(0)
{
}


bool
PaymentChoice::Payable() const
{
	return status == "payment-possible" && !total.empty();
}


PaymentOffer::PaymentOffer()
	:
	choiceCount(0),
	defaultChoice(-1)
{
}


// "2 × Monthly subscription" for the token outputs of a choice
static std::vector<std::string>
ChoiceOutputs(const JsonValue& outputs, const JsonValue& families)
{
	std::vector<std::string> receives;
	for (size_t i = 0; i < outputs.Size(); i++) {
		const JsonValue& output = outputs.At(i);
		if (output.Get("type").AsString() != "token")
			continue;
		std::string slug = output.Get("token_family_slug").AsString();
		std::string name = families.Get(slug).Get("name").AsString();
		if (name.empty())
			name = slug;
		int64 count = output.Get("count").AsInt(1);
		if (count < 1)
			count = 1;
		std::string text;
		if (count > 1) {
			char number[24];
			snprintf(number, sizeof(number), "%lld × ", (long long)count);
			text = number;
		}
		receives.push_back(text + name);
	}
	return receives;
}


bool
ParsePaymentOffer(const JsonValue& transaction, const std::string& prepareStatus,
	const JsonValue& choices, PaymentOffer& _offer)
{
	if (!transaction.IsObject())
		return false;

	PaymentOffer offer;
	offer.transactionId = transaction.Get("transactionId").AsString();
	if (offer.transactionId.empty())
		return false;
	offer.stateMajor = transaction.Get("txState").Get("major").AsString();
	const JsonValue& info = transaction.Get("info");
	offer.merchant = info.Get("merchant").Get("name").AsString();
	offer.summary = info.Get("summary").AsString();
	offer.status = prepareStatus;
	offer.price = transaction.Get("amountRaw").AsString();

	// wallet-core 1.6 reports 0 as the effective amount until the user
	// picks a choice: never show that as the total
	Amount price;
	Amount total;
	if (Amount::Parse(transaction.Get("amountEffective").AsString(), total)
		&& (!total.IsZero()
			|| (Amount::Parse(offer.price, price) && price.IsZero()))) {
		offer.total = total.ToString();
	}

	const JsonValue& list = choices.Get("choices");
	const JsonValue& contract = choices.Get("contractTerms");
	for (size_t i = 0; list.IsArray() && i < list.Size(); i++) {
		const JsonValue& entry = list.At(i);
		const JsonValue& terms = contract.Get("choices").At(i);
		PaymentChoice choice;
		choice.index = (int32)i;
		choice.description = terms.Get("description").AsString();
		choice.price = entry.Get("amountRaw").AsString();
		if (choice.price.empty())
			choice.price = terms.Get("amount").AsString();
		// missing when the balance does not suffice
		choice.total = entry.Get("amountEffective").AsString();
		choice.status = entry.Get("status").AsString();
		const JsonValue& tokens = entry.Get("tokenDetails");
		choice.tokensRequested = (int32)tokens.Get("tokensRequested").AsInt();
		choice.tokensAvailable = (int32)tokens.Get("tokensAvailable").AsInt();
		choice.receives = ChoiceOutputs(terms.Get("outputs"),
			contract.Get("token_families"));
		offer.choices.push_back(choice);
	}
	if (!offer.choices.empty()) {
		const PaymentChoice& first = offer.choices[0];
		offer.choiceCount = (int32)offer.choices.size();
		offer.status = first.status;
		if (!first.price.empty())
			offer.price = first.price;
		offer.total = first.total;
		const JsonValue& index = choices.Get("defaultChoiceIndex");
		if (!index.IsNull() && index.AsInt(-1) >= 0
			&& index.AsInt(-1) < (int64)offer.choices.size()) {
			offer.defaultChoice = (int32)index.AsInt();
		}
	}

	_offer = offer;
	return true;
}


TemplateOffer::TemplateOffer()
	:
	supported(false),
	askAmount(false),
	askSummary(false)
{
}


static std::string
CurrencyOf(const std::string& amountOrCurrency)
{
	return amountOrCurrency.substr(0, amountOrCurrency.find(':'));
}


bool
ParseTemplateOffer(const JsonValue& result, TemplateOffer& _offer)
{
	const JsonValue& details = result.Get("templateDetails");
	const JsonValue& contract = details.Get("template_contract");
	if (!contract.IsObject())
		return false;

	TemplateOffer offer;
	std::string type = contract.Get("template_type").AsString();
	offer.supported = (type.empty() || type == "fixed-order")
		&& contract.Get("choices").Size() == 0;
	offer.merchant = details.Get("merchant").Get("name").AsString();
	offer.amount = contract.Get("amount").AsString();
	offer.summary = contract.Get("summary").AsString();
	offer.askAmount = offer.amount.empty();
	offer.askSummary = offer.summary.empty();

	// "amount" in the defaults is an amount or just a currency
	const JsonValue& defaults = details.Get("editable_defaults");
	std::string defaultAmount = defaults.Get("amount").AsString();
	if (defaultAmount.find(':') != std::string::npos)
		offer.defaultAmount = defaultAmount;
	offer.defaultSummary = defaults.Get("summary").AsString();

	const JsonValue& supported = result.Get("supportedCurrencies");
	if (!offer.amount.empty())
		offer.currency = CurrencyOf(offer.amount);
	else if (!details.Get("required_currency").AsString().empty())
		offer.currency = details.Get("required_currency").AsString();
	else if (!contract.Get("currency").AsString().empty())
		offer.currency = contract.Get("currency").AsString();
	else if (!defaultAmount.empty())
		offer.currency = CurrencyOf(defaultAmount);
	else if (details.Get("exchange_candidates").Size() > 0) {
		offer.currency = details.Get("exchange_candidates").At(0)
			.Get("currency").AsString();
	} else if (supported.Size() == 1)
		offer.currency = supported.At(0).AsString();

	_offer = offer;
	return true;
}


BankWithdrawal::BankWithdrawal()
	:
	askAmount(false)
{
}


bool
ParseBankWithdrawal(const JsonValue& result, BankWithdrawal& _withdrawal)
{
	const JsonValue& info = result.Get("info");
	if (!info.IsObject() || result.Get("transactionId").AsString().empty())
		return false;

	BankWithdrawal withdrawal;
	withdrawal.transactionId = result.Get("transactionId").AsString();
	withdrawal.status = info.Get("status").AsString();
	withdrawal.exchange = info.Get("defaultExchangeBaseUrl").AsString();
	if (withdrawal.exchange.empty()) {
		withdrawal.exchange = info.Get("possibleExchanges").At(0)
			.Get("exchangeBaseUrl").AsString();
	}
	withdrawal.amount = info.Get("amount").AsString();
	withdrawal.askAmount = info.Get("editableAmount").AsBool();
	withdrawal.currency = info.Get("currency").AsString();
	if (withdrawal.currency.empty())
		withdrawal.currency = CurrencyOf(withdrawal.amount);

	// a choice only when the bank leaves it open and there is one to make
	const JsonValue& possible = info.Get("possibleExchanges");
	if (info.Get("editableExchange").AsBool()) {
		for (size_t i = 0; i < possible.Size(); i++) {
			const JsonValue& entry = possible.At(i);
			std::string url = entry.Get("exchangeBaseUrl").AsString();
			std::string currency = entry.Get("currency").AsString();
			if (url.empty() || (!withdrawal.currency.empty()
					&& !currency.empty() && currency != withdrawal.currency)) {
				continue;
			}
			if (std::find(withdrawal.exchanges.begin(),
					withdrawal.exchanges.end(), url)
					== withdrawal.exchanges.end()) {
				withdrawal.exchanges.push_back(url);
			}
		}
		if (withdrawal.exchanges.size() < 2)
			withdrawal.exchanges.clear();
	}
	withdrawal.minAmount = info.Get("minAmount").AsString();
	// libeufin-bank names a minimum of 0
	Amount minimum;
	if (Amount::Parse(withdrawal.minAmount, minimum) && minimum.IsZero())
		withdrawal.minAmount.clear();
	withdrawal.maxAmount = info.Get("maxAmount").AsString();
	withdrawal.wireFee = info.Get("wireFee").AsString();

	_withdrawal = withdrawal;
	return true;
}


bool
ParseBankAccounts(const JsonValue& result, std::vector<BankAccount>& _accounts)
{
	const JsonValue& list = result.Get("accounts");
	if (!list.IsArray())
		return false;

	std::vector<BankAccount> accounts;
	for (size_t i = 0; i < list.Size(); i++) {
		const JsonValue& entry = list.At(i);
		BankAccount account;
		account.id = entry.Get("bankAccountId").AsString();
		account.paytoUri = entry.Get("paytoUri").AsString();
		if (account.id.empty() || account.paytoUri.empty())
			continue;
		account.label = entry.Get("label").AsString();
		account.holder = PaytoParameter(account.paytoUri, "receiver-name");
		const JsonValue& currencies = entry.Get("currencies");
		for (size_t j = 0; j < currencies.Size(); j++)
			account.currencies.push_back(currencies.At(j).AsString());
		accounts.push_back(account);
	}
	_accounts = accounts;
	return true;
}


std::vector<BankAccount>
DepositAccounts(const std::vector<BankAccount>& accounts,
	const std::string& currency, const std::vector<std::string>& bankHosts)
{
	std::vector<BankAccount> usable;
	std::vector<std::string> keys;
	for (size_t i = 0; i < accounts.size(); i++) {
		const BankAccount& account = accounts[i];
		if (!account.currencies.empty()
			&& std::find(account.currencies.begin(), account.currencies.end(),
				currency) == account.currencies.end()) {
			continue;
		}
		std::string key = PaytoAccountKey(account.paytoUri);
		if (bankHosts.empty()) {
			if (key.compare(0, 5, "iban:") != 0)
				continue;
		} else {
			std::string host = PaytoTalerBankHost(account.paytoUri);
			if (host.empty() || std::find(bankHosts.begin(), bankHosts.end(),
					host) == bankHosts.end()) {
				continue;
			}
		}

		std::vector<std::string>::iterator known
			= std::find(keys.begin(), keys.end(), key);
		if (known == keys.end()) {
			keys.push_back(key);
			usable.push_back(account);
		} else if (usable[known - keys.begin()].label.empty()
			&& !account.label.empty()) {
			usable[known - keys.begin()] = account;
		}
	}
	return usable;
}


std::string
MaxDepositAmount(const JsonValue& result)
{
	// wallet-core 1.6: what can be transferred now; before, the amount
	// left after the deposit fees (read from its sources, not run)
	std::string amount = result.Get("material").Get("instructedAmount")
		.AsString();
	if (amount.empty())
		amount = result.Get("rawAmount").AsString();
	return amount;
}


bool
ParseExchanges(const JsonValue& result, std::vector<ExchangeSummary>& _exchanges)
{
	const JsonValue& list = result.Get("exchanges");
	if (!list.IsArray())
		return false;

	_exchanges.clear();
	for (size_t i = 0; i < list.Size(); i++) {
		const JsonValue& entry = list.At(i);
		ExchangeSummary exchange;
		exchange.baseUrl = entry.Get("exchangeBaseUrl").AsString();
		exchange.currency = entry.Get("currency").AsString();
		exchange.tosStatus = entry.Get("tosStatus").AsString();
		exchange.entryStatus = entry.Get("exchangeEntryStatus").AsString();
		exchange.updateStatus = entry.Get("exchangeUpdateStatus").AsString();
		if (!exchange.baseUrl.empty())
			_exchanges.push_back(exchange);
	}
	return true;
}
