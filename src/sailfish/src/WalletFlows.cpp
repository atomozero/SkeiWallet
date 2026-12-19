/*
 * Copyright 2026, Andrea Bernardi.
 * Copyright 2026, SkeiWallet contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */

// What a taler:// link starts: paying an order, withdrawing money the bank
// sends, asking for a refund, adding an exchange. The same steps as the
// Haiku application, with the questions asked by QML dialogs.


#include "WalletBridge.h"

#include <QLocale>
#include <QTimer>

#include "MarkdownText.h"
#include "TalerUri.h"
#include "WalletText.h"


// an order is claimed from the merchant: ask again this often, this many
// times
static const int kPayDetailsRetryDelay = 1000;
static const int kPayDetailsMaxAttempts = 120;


static QString
ToQString(const std::string& text)
{
	return QString::fromUtf8(text.c_str(), static_cast<int>(text.length()));
}


static QString
AmountText(const std::string& amountString)
{
	return ToQString(WalletText::FormatAmountString(amountString));
}


// What the total costs above the price, empty if nothing or unknown.
static QString
FeesBetween(const std::string& total, const std::string& price)
{
	Amount totalAmount;
	Amount priceAmount;
	Amount fees;
	if (!Amount::Parse(total, totalAmount) || !Amount::Parse(price, priceAmount)
		|| !Amount::Subtract(totalAmount, priceAmount, fees) || fees.IsZero())
		return QString();
	return ToQString(WalletText::FormatAmount(fees));
}


// Terms of service as Qt rich text (StyledText): Markdown is read the way
// the Haiku application reads it, with the headings in bold.
static QString
TermsText(const std::string& content)
{
	if (!LooksLikeMarkdown(content))
		return ToQString(content).toHtmlEscaped().replace("\n", "<br>");

	std::vector<TextHeading> headings;
	std::string text = MarkdownToText(content, headings);
	QString html;
	size_t done = 0;
	for (size_t i = 0; i < headings.size(); i++) {
		const TextHeading& heading = headings[i];
		if (heading.offset < done || heading.offset + heading.length
				> text.length())
			continue;
		html += ToQString(text.substr(done, heading.offset - done))
			.toHtmlEscaped();
		html += "<b>" + ToQString(text.substr(heading.offset,
			heading.length)).toHtmlEscaped() + "</b>";
		done = heading.offset + heading.length;
	}
	html += ToQString(text.substr(done)).toHtmlEscaped();
	return html.replace("\n", "<br>");
}


static QVariantMap
Detail(const QString& label, const QString& value)
{
	QVariantMap detail;
	detail["label"] = label;
	detail["value"] = value;
	return detail;
}


// #pragma mark - links


bool
WalletBridge::isTalerUri(const QString& text) const
{
	return ParseTalerUri(text.trimmed().toStdString()).action
		!= TALER_URI_INVALID;
}


void
WalletBridge::openUrls(const QStringList& urls)
{
	emit raiseRequested();
	for (int i = 0; i < urls.size(); i++) {
		if (isTalerUri(urls[i])) {
			openUri(urls[i]);
			return;
		}
	}
}


void
WalletBridge::openUri(const QString& text)
{
	TalerUri uri = ParseTalerUri(text.trimmed().toStdString());
	if (uri.action == TALER_URI_INVALID) {
		emit message(tr("Not a Taler link"),
			tr("The text is not a Taler link. Taler links start with "
				"\"taler://\"."));
		return;
	}
	if (!fReady) {
		fPendingUris.append(text);
		emit notice(tr("The link will be opened once the wallet is ready."));
		return;
	}

	// a new flow: answers to the previous one are dropped
	fFlow = (fFlow + 1) % (1 << 16);
	if (fFlow == 0)
		fFlow = 1;

	const std::string& normalized = uri.normalized;
	switch (uri.action) {
		case TALER_URI_PAY:
			_SetActivity(tr("Loading the order…"));
			fClient.PreparePayForUri(normalized,
				_Reply(kRequestPreparePay, true));
			break;
		case TALER_URI_WITHDRAW:
			_SetActivity(tr("Contacting the bank…"));
			fClient.PrepareBankIntegratedWithdrawal(normalized,
				_Reply(kRequestPrepareWithdrawal, true));
			break;
		case TALER_URI_REFUND:
			_SetActivity(tr("Requesting the refund…"));
			fClient.StartRefundQueryForUri(normalized,
				_Reply(kRequestRefund, true));
			break;
		case TALER_URI_ADD_EXCHANGE:
			_SetActivity(tr("Adding the exchange…"));
			fClient.AddExchange(normalized, _Reply(kRequestAddExchange, true));
			break;
		default:
			emit message(tr("Not supported yet"),
				tr("This kind of Taler link is not supported by this "
					"version of SkeiWallet."));
			break;
	}
}


void
WalletBridge::cancelTransaction(const QString& transactionId)
{
	if (transactionId.isEmpty())
		return;
	fClient.GetTransactionById(transactionId.toStdString(),
		_Reply(kRequestCancelLookup));
}


// The answers of every flow request, and of the cancel requests; false if
// the request is none of them.
bool
WalletBridge::_HandleFlowResult(int request, const WalletResult& result)
{
	switch (request) {
		case kRequestCancelLookup:
		case kRequestCancel:
		case kRequestRefund:
		case kRequestAddExchange:
		case kRequestPreparePay:
		case kRequestPayDetails:
		case kRequestPayChoices:
		case kRequestConfirmPay:
		case kRequestPrepareWithdrawal:
		case kRequestWithdrawalTos:
		case kRequestAcceptTos:
		case kRequestConfirmWithdrawal:
			break;
		default:
			return false;
	}

	if (!result.ok) {
		_FlowFailed(request, result);
		return true;
	}

	switch (request) {
		case kRequestCancelLookup:
		{
			// A declined offer would otherwise stay in the history as
			// "awaiting your confirmation" forever.
			TransactionSummary summary;
			if (!ParseTransaction(result.result, summary))
				break;
			if (summary.HasAction("abort")) {
				fClient.AbortTransaction(summary.transactionId,
					_Reply(kRequestCancel));
			} else if (summary.HasAction("delete")) {
				fClient.DeleteTransaction(summary.transactionId,
					_Reply(kRequestCancel));
			}
			break;
		}
		case kRequestCancel:
			refresh();
			break;

		case kRequestRefund:
			_SetActivity(QString());
			emit notice(tr("Refund requested."));
			refresh();
			break;
		case kRequestAddExchange:
			_SetActivity(QString());
			emit notice(tr("Exchange added."));
			break;

		case kRequestPreparePay:
			// the details come from the transaction; the prepare status
			// tells whether the balance suffices
			fPayTransactionId = result.result.Get("transactionId").AsString();
			fPayStatus = result.result.Get("status").AsString();
			fPayAttempt = 0;
			_LoadPayDetails();
			break;
		case kRequestPayDetails:
		{
			// still claiming the order from the merchant: ask again shortly
			const std::string major
				= result.result.Get("txState").Get("major").AsString();
			if (major == "pending" && fPayAttempt < kPayDetailsMaxAttempts) {
				fPayAttempt++;
				int flow = fFlow;
				QTimer::singleShot(kPayDetailsRetryDelay, this, [this, flow]() {
					if (flow == fFlow)
						_LoadPayDetails();
				});
				break;
			}
			// wallet-core after 1.2.x tells the status and the total only
			// through the choices
			if (major == "dialog" && fPayStatus.empty()) {
				fPayTransaction = result.result;
				fClient.GetChoicesForPayment(fPayTransactionId,
					_Reply(kRequestPayChoices, true));
				break;
			}
			_HandlePayDetails(result.result, JsonValue());
			break;
		}
		case kRequestPayChoices:
			_HandlePayDetails(fPayTransaction, result.result);
			break;
		case kRequestConfirmPay:
			_SetActivity(QString());
			emit notice(result.result.Get("type").AsString() == "done"
				? tr("Payment completed.")
				: tr("The payment is being processed."));
			refresh();
			break;

		case kRequestPrepareWithdrawal:
			_HandlePrepareWithdrawal(result.result);
			break;
		case kRequestWithdrawalTos:
		{
			std::string status = result.result.Get("tosStatus").AsString();
			if (status == "accepted" || status == "missing-tos") {
				_AskConfirmWithdrawal();
				break;
			}
			_SetActivity(QString());
			QVariantMap terms;
			terms["exchange"] = ToQString(
				WalletText::HostOf(fWithdrawal.exchange));
			terms["intro"] = tr("This is the first time you use the exchange "
				"%1. Please read and accept its terms of service to continue "
				"the withdrawal.").arg(terms["exchange"].toString());
			terms["content"] = TermsText(
				result.result.Get("content").AsString());
			emit exchangeTos(terms);
			break;
		}
		case kRequestAcceptTos:
			_AskConfirmWithdrawal();
			break;
		case kRequestConfirmWithdrawal:
			_SetActivity(QString());
			// what is left to do (confirming at the bank) is shown in the
			// transaction's status
			emit notice(tr("Withdrawal started."));
			refresh();
			break;
	}
	return true;
}


void
WalletBridge::_FlowFailed(int request, const WalletResult& result)
{
	_SetActivity(QString());
	QString explanation = ToQString(
		WalletText::ErrorExplanation(result.errorCode));

	switch (request) {
		case kRequestCancelLookup:
		case kRequestCancel:
			// the transaction stays listed, the user can try again from
			// its details
			refresh();
			break;
		case kRequestRefund:
			emit message(tr("Refund"), explanation);
			break;
		case kRequestAddExchange:
			emit message(tr("Exchanges"), explanation);
			break;
		case kRequestPayChoices:
			// without the choices neither the total nor the balance check
			// is known: do not offer to pay
			emit message(tr("Payment"), explanation);
			cancelTransaction(ToQString(fPayTransactionId));
			break;
		case kRequestPreparePay:
		case kRequestPayDetails:
			emit message(tr("Payment"), explanation);
			break;
		case kRequestConfirmPay:
			emit message(tr("Payment"), explanation);
			refresh();
			break;
		default:
			emit message(tr("Withdrawal"), explanation);
			break;
	}
}


// #pragma mark - payment


void
WalletBridge::_LoadPayDetails()
{
	fClient.GetTransactionById(fPayTransactionId,
		_Reply(kRequestPayDetails, true));
}


void
WalletBridge::_HandlePayDetails(const JsonValue& transaction,
	const JsonValue& choices)
{
	_SetActivity(QString());
	PaymentOffer offer;
	ParsePaymentOffer(transaction, fPayStatus, choices, offer);
	QString transactionId = ToQString(offer.transactionId);

	if (offer.status == "already-confirmed" || offer.stateMajor == "done") {
		emit message(tr("Payment"),
			tr("This order has already been paid with this wallet."));
		return;
	}
	QString notLoaded = tr("The order could not be loaded from the "
		"merchant. Check the payment link, or ask the merchant for a new "
		"one.");
	if (offer.stateMajor != "dialog") {
		// failed, expired or aborted while fetching the order
		emit message(tr("Payment"), notLoaded);
		return;
	}
	QString merchant = ToQString(offer.merchant);
	if (merchant.isEmpty())
		merchant = tr("The merchant");

	QVariantMap map;
	map["transactionId"] = transactionId;
	map["merchant"] = merchant;
	map["summary"] = ToQString(offer.summary);
	map["note"] = tr("The money is paid from the coins in this wallet. The "
		"merchant does not learn who you are.");
	QVariantList choiceList;

	if (offer.choices.size() <= 1) {
		if (offer.status == "insufficient-balance") {
			emit message(tr("Payment"), tr("%1 asks for %2, which is more "
				"than this wallet can pay at the moment.\n\nWithdraw more "
				"money from your bank, then open the payment link again.")
				.arg(merchant, AmountText(offer.price)));
			cancelTransaction(transactionId);
			return;
		}
		if (offer.total.empty()) {
			// never ask the user to pay an amount wallet-core did not
			// confirm
			emit message(tr("Payment"), notLoaded);
			cancelTransaction(transactionId);
			return;
		}
		map["intro"] = tr("%1 asks you to pay for this order. Please check "
			"the details before you confirm.").arg(merchant);
		QVariantList details;
		details.append(Detail(tr("Price"), AmountText(offer.price)));
		QString fees = FeesBetween(offer.total, offer.price);
		if (!fees.isEmpty())
			details.append(Detail(tr("Fees"), fees));
		details.append(Detail(tr("Total"), AmountText(offer.total)));
		map["details"] = details;

		QVariantMap choice;
		choice["index"] = -1;
		choice["payable"] = true;
		choice["total"] = ToQString(offer.total);
		choice["button"] = tr("Pay %1").arg(AmountText(offer.total));
		choiceList.append(choice);
		map["defaultChoice"] = 0;
		map["choices"] = choiceList;
		emit payOffer(map);
		return;
	}

	bool anyPayable = false;
	for (size_t i = 0; i < offer.choices.size(); i++)
		anyPayable = anyPayable || offer.choices[i].Payable();
	if (!anyPayable) {
		emit message(tr("Payment"), tr("%1 offers several ways to pay for "
			"this order, but this wallet cannot pay any of them at the "
			"moment.\n\nWithdraw more money from your bank, then open the "
			"payment link again.").arg(merchant));
		cancelTransaction(transactionId);
		return;
	}

	map["intro"] = tr("%1 offers several ways to pay for this order. Choose "
		"one, and check it before you confirm.").arg(merchant);
	for (size_t i = 0; i < offer.choices.size(); i++) {
		const PaymentChoice& choice = offer.choices[i];
		QString name = ToQString(choice.description);
		if (name.isEmpty())
			name = tr("Choice %1").arg(i + 1);

		QStringList about;
		if (choice.Payable()) {
			QString fees = FeesBetween(choice.total, choice.price);
			if (!fees.isEmpty()) {
				about.append(tr("Price %1, fees %2.")
					.arg(AmountText(choice.price), fees));
			}
			if (choice.tokensRequested > 0) {
				about.append(tr("Uses something this merchant gave you "
					"before, such as a subscription or a voucher."));
			}
		} else if (choice.tokensRequested > choice.tokensAvailable) {
			about.append(tr("Needs something this merchant gave you before, "
				"such as a subscription or a voucher, which this wallet "
				"does not have."));
		} else {
			about.append(tr("This wallet does not have enough money for "
				"it."));
		}
		if (!choice.receives.empty()) {
			QStringList receives;
			for (size_t j = 0; j < choice.receives.size(); j++)
				receives.append(ToQString(choice.receives[j]));
			about.append(tr("You also get: %1.")
				.arg(receives.join(", ")));
		}

		QVariantMap entry;
		entry["index"] = choice.index;
		entry["name"] = name;
		// the total if it can be paid, else the merchant's price
		entry["amount"] = AmountText(choice.Payable() ? choice.total
			: choice.price);
		entry["about"] = about.join(" ");
		entry["payable"] = choice.Payable();
		// wallet-core refuses if the total changed since it was shown
		entry["total"] = ToQString(choice.total);
		entry["button"] = tr("Pay %1").arg(AmountText(choice.total));
		choiceList.append(entry);
	}
	map["choices"] = choiceList;
	map["defaultChoice"] = offer.defaultChoice;
	emit payOffer(map);
}


void
WalletBridge::confirmPay(const QString& transactionId, int choiceIndex,
	const QString& expectedTotal)
{
	_SetActivity(tr("Paying…"));
	if (choiceIndex >= 0) {
		fClient.ConfirmPayChoice(transactionId.toStdString(), choiceIndex,
			expectedTotal.toStdString(), _Reply(kRequestConfirmPay, true));
	} else {
		fClient.ConfirmPay(transactionId.toStdString(),
			_Reply(kRequestConfirmPay, true));
	}
}


// #pragma mark - withdrawal


void
WalletBridge::_HandlePrepareWithdrawal(const JsonValue& result)
{
	_SetActivity(QString());
	BankWithdrawal withdrawal;
	if (!ParseBankWithdrawal(result, withdrawal)) {
		emit message(tr("Withdrawal"),
			tr("The details of this withdrawal could not be loaded."));
		return;
	}
	if (withdrawal.status == "confirmed" || withdrawal.status == "aborted") {
		emit message(tr("Withdrawal"), withdrawal.status == "confirmed"
			? tr("This withdrawal has already been confirmed.")
			: tr("The bank has cancelled this withdrawal."));
		return;
	}
	fWithdrawal = withdrawal;
	fWithdrawalAmount.clear();

	if (withdrawal.exchanges.empty()) {
		_ContinueWithdrawal();
		return;
	}

	// the bank leaves it to the user which exchange issues the coins
	QVariantMap map;
	map["amount"] = withdrawal.amount.empty()
		? ToQString(withdrawal.currency) : AmountText(withdrawal.amount);
	QVariantList exchanges;
	int proposed = 0;
	for (size_t i = 0; i < withdrawal.exchanges.size(); i++) {
		const std::string& url = withdrawal.exchanges[i];
		QVariantMap exchange;
		exchange["url"] = ToQString(url);
		exchange["host"] = ToQString(WalletText::HostOf(url));
		exchange["proposed"] = url == withdrawal.exchange;
		if (url == withdrawal.exchange)
			proposed = static_cast<int>(i);
		exchanges.append(exchange);
	}
	map["exchanges"] = exchanges;
	map["proposed"] = proposed;
	emit withdrawalExchanges(map);
}


void
WalletBridge::chooseWithdrawalExchange(const QString& exchange)
{
	fWithdrawal.exchange = exchange.toStdString();
	fWithdrawal.exchanges.clear();
	_ContinueWithdrawal();
}


void
WalletBridge::_ContinueWithdrawal()
{
	QString transactionId = ToQString(fWithdrawal.transactionId);
	if (fWithdrawal.exchange.empty()) {
		emit message(tr("Withdrawal"), tr("The bank did not name an exchange "
			"for this withdrawal, so it cannot be completed."));
		cancelTransaction(transactionId);
		return;
	}
	if (fWithdrawal.askAmount) {
		QVariantMap map;
		map["currency"] = ToQString(fWithdrawal.currency);
		map["amount"] = ToQString(
			WalletText::AmountInputText(fWithdrawal.amount));
		QStringList limits;
		if (!fWithdrawal.minAmount.empty())
			limits.append(tr("At least %1.").arg(
				AmountText(fWithdrawal.minAmount)));
		if (!fWithdrawal.maxAmount.empty())
			limits.append(tr("At most %1.").arg(
				AmountText(fWithdrawal.maxAmount)));
		map["limits"] = limits.join(" ");
		emit withdrawalAmount(map);
		return;
	}
	if (fWithdrawal.amount.empty()) {
		emit message(tr("Withdrawal"), tr("Choose the amount on your bank's "
			"website first, then open the link again."));
		cancelTransaction(transactionId);
		return;
	}
	fWithdrawalAmount = fWithdrawal.amount;
	_CheckWithdrawalTos();
}


QString
WalletBridge::withdrawalAmountError(const QString& text) const
{
	Amount amount;
	if (!WalletText::ParseAmountInput(text.toStdString(),
			fWithdrawal.currency, amount)) {
		return tr("Enter the amount to withdraw, for example %1.")
			.arg(ToQString(WalletText::AmountInputExample()));
	}
	Amount limit;
	if (Amount::Parse(fWithdrawal.minAmount, limit)
		&& limit.Currency() == amount.Currency()
		&& Amount::Compare(amount, limit) < 0) {
		return tr("Your bank asks for at least %1.")
			.arg(ToQString(WalletText::FormatAmount(limit)));
	}
	if (Amount::Parse(fWithdrawal.maxAmount, limit)
		&& limit.Currency() == amount.Currency()
		&& Amount::Compare(amount, limit) > 0) {
		return tr("Your bank allows at most %1.")
			.arg(ToQString(WalletText::FormatAmount(limit)));
	}
	return QString();
}


void
WalletBridge::setWithdrawalAmount(const QString& text)
{
	Amount amount;
	if (!withdrawalAmountError(text).isEmpty()
		|| !WalletText::ParseAmountInput(text.toStdString(),
			fWithdrawal.currency, amount)) {
		return;
	}
	fWithdrawalAmount = amount.ToString();
	_CheckWithdrawalTos();
}


void
WalletBridge::_CheckWithdrawalTos()
{
	_SetActivity(tr("Asking the exchange…"));
	fClient.GetExchangeTos(fWithdrawal.exchange,
		QLocale().name().left(2).toStdString(),
		_Reply(kRequestWithdrawalTos, true));
}


void
WalletBridge::acceptTos()
{
	_SetActivity(tr("Asking the exchange…"));
	fClient.SetExchangeTosAccepted(fWithdrawal.exchange,
		_Reply(kRequestAcceptTos, true));
}


void
WalletBridge::_AskConfirmWithdrawal()
{
	_SetActivity(QString());
	QVariantMap map;
	QString amount = AmountText(fWithdrawalAmount);
	map["amount"] = amount;
	map["exchange"] = ToQString(WalletText::HostOf(fWithdrawal.exchange));
	Amount fee;
	map["wireFee"] = Amount::Parse(fWithdrawal.wireFee, fee) && !fee.IsZero()
		? ToQString(WalletText::FormatAmount(fee)) : QString();
	map["button"] = tr("Withdraw %1").arg(amount);
	emit withdrawalReady(map);
}


void
WalletBridge::confirmWithdrawal()
{
	_SetActivity(tr("Starting the withdrawal…"));
	fClient.ConfirmWithdrawal(fWithdrawal.transactionId, fWithdrawal.exchange,
		fWithdrawalAmount, _Reply(kRequestConfirmWithdrawal, true));
}


void
WalletBridge::cancelWithdrawal()
{
	_SetActivity(QString());
	cancelTransaction(ToQString(fWithdrawal.transactionId));
}
