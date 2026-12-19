/*
 * Copyright 2026, Andrea Bernardi.
 * Copyright 2026, SkeiWallet contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "WalletBridge.h"

#include <QDateTime>

#include <algorithm>

#include "EmbeddedTransport.h"
#include "Notifications.h"
#include "WalletModels.h"
#include "WalletText.h"


// the main page shows this many of the latest transactions
static const size_t kRecentTransactions = 100;


static QString
ToQString(const std::string& text)
{
	return QString::fromUtf8(text.c_str(), static_cast<int>(text.length()));
}


static bool
IsNewer(const TransactionSummary& first, const TransactionSummary& second)
{
	return first.timestamp > second.timestamp;
}


static bool
IsFinished(const TransactionSummary& transaction)
{
	return transaction.stateMajor == "done";
}


static bool
IsFailed(const TransactionSummary& transaction)
{
	const std::string& major = transaction.stateMajor;
	return major == "failed" || major == "aborted" || major == "expired";
}


// Coins renewed for nothing: wallet-core housekeeping the user did not ask
// for and that moved no money.
static bool
IsHousekeeping(const TransactionSummary& transaction)
{
	return transaction.type == "refresh"
		&& transaction.amountEffective.IsZero();
}


static QString
TitleOf(const TransactionSummary& transaction)
{
	const std::string& summary = transaction.summary;
	if (summary.compare(0, 8, "https://") == 0
		|| summary.compare(0, 7, "http://") == 0) {
		// a withdrawal is summarised by its exchange's URL
		return ToQString(WalletText::HostOf(summary));
	}
	if (!summary.empty())
		return ToQString(summary);
	return ToQString(WalletText::TransactionTypeLabel(transaction.type));
}


// The difference between what was asked and what moved: what the
// exchange and the merchant kept. Zero if there is none or it is unknown.
static Amount
FeesOf(const TransactionSummary& transaction)
{
	Amount fees;
	const Amount& raw = transaction.amountRaw;
	const Amount& effective = transaction.amountEffective;
	bool known = transaction.incoming
		? Amount::Subtract(raw, effective, fees)
		: Amount::Subtract(effective, raw, fees);
	if (!known)
		return Amount::Zero(effective.Currency());
	return fees;
}


static void
AddDetail(QVariantList& details, const QString& label, const QString& value)
{
	if (value.isEmpty())
		return;
	QVariantMap detail;
	detail["label"] = label;
	detail["value"] = value;
	details.append(detail);
}


WalletBridge::WalletBridge(const QString& databasePath, QObject* parent)
	:
	QObject(parent),
	fDatabasePath(databasePath),
	fStarted(false),
	fReady(false),
	fBusy(false),
	fFlow(0),
	fPayAttempt(0)
{
	qRegisterMetaType<WalletResult>("WalletResult");
	connect(this, &WalletBridge::_resultArrived, this,
		&WalletBridge::_HandleResult, Qt::QueuedConnection);
	connect(this, &WalletBridge::_notificationArrived, this,
		&WalletBridge::_HandleNotification, Qt::QueuedConnection);
	connect(this, &WalletBridge::_connectionClosed, this,
		&WalletBridge::_HandleClosed, Qt::QueuedConnection);

	fClient.SetNotificationHandler([this](const JsonValue& payload) {
		int refresh = NotificationRefresh(payload);
		if (refresh != kRefreshNothing)
			emit _notificationArrived(refresh);
	});
	fClient.SetClosedHandler([this](const std::string& reason) {
		emit _connectionClosed(ToQString(reason));
	});
}


WalletBridge::~WalletBridge()
{
	// stops wallet-core and waits for its thread: no callback comes later
	fClient.Disconnect();
}


void
WalletBridge::start()
{
	if (fStarted)
		return;
	fStarted = true;

	_SetStatus(tr("Opening the wallet…"), QString(), true);
	std::string error;
	if (!fClient.Connect(new EmbeddedTransport(fDatabasePath.toStdString()),
			error)) {
		fStarted = false;
		_SetStatus(tr("The built-in wallet could not start"),
			ToQString(error), false);
		return;
	}
	fClient.InitWallet(false, _Reply(kRequestInit));
}


void
WalletBridge::refresh()
{
	if (!fReady)
		return;
	fClient.GetBalances(_Reply(kRequestBalances));
	fClient.GetAllTransactions(_Reply(kRequestTransactions));
}


QVariantMap
WalletBridge::transaction(const QString& id) const
{
	QVariantMap map;
	std::string wanted = id.toStdString();
	for (size_t i = 0; i < fTransactions.size(); i++) {
		const TransactionSummary& transaction = fTransactions[i];
		if (transaction.transactionId != wanted)
			continue;

		map["title"] = TitleOf(transaction);
		map["type"] = ToQString(
			WalletText::TransactionTypeLabel(transaction.type));
		map["amount"] = ToQString(WalletText::FormatSignedAmount(
			transaction.amountEffective, transaction.incoming));
		map["incoming"] = transaction.incoming;
		map["finished"] = IsFinished(transaction);
		map["failed"] = IsFailed(transaction);
		map["attention"] = WalletText::TransactionNeedsAttention(transaction);
		map["state"] = ToQString(WalletText::TransactionStateLabel(transaction));
		map["problem"] = ToQString(
			WalletText::TransactionProblemText(transaction));

		QVariantList details;
		AddDetail(details, tr("Status"), map["state"].toString());
		if (transaction.timestamp != 0) {
			AddDetail(details, tr("Date"), ToQString(WalletText::FormatDateTime(
				static_cast<time_t>(transaction.timestamp))));
		}
		Amount fees = FeesOf(transaction);
		if (fees.IsZero()) {
			AddDetail(details, tr("Amount"), ToQString(
				WalletText::FormatAmount(transaction.amountEffective)));
		} else {
			AddDetail(details, tr("Amount"), ToQString(
				WalletText::FormatAmount(transaction.amountRaw)));
			AddDetail(details, tr("Fees"),
				ToQString(WalletText::FormatAmount(fees)));
			AddDetail(details, transaction.incoming ? tr("Received")
				: tr("Total paid"), ToQString(
					WalletText::FormatAmount(transaction.amountEffective)));
		}
		AddDetail(details, tr("Merchant"), ToQString(transaction.merchant));
		if (transaction.description != transaction.summary) {
			AddDetail(details, tr("Description"),
				ToQString(transaction.description));
		}
		AddDetail(details, tr("Exchange"), ToQString(
			WalletText::HostOf(transaction.exchangeBaseUrl)));
		AddDetail(details, tr("Bank account"),
			ToQString(transaction.targetPayto));
		if (!IsFinished(transaction) && !transaction.transfer.payto.empty()) {
			AddDetail(details, tr("Transfer to"),
				ToQString(transaction.transfer.receiverName));
			AddDetail(details, tr("Transfer subject"),
				ToQString(transaction.transfer.subject));
			AddDetail(details, tr("Transfer amount"), ToQString(
				WalletText::FormatAmountString(transaction.transfer.amount)));
		}
		map["details"] = details;
		break;
	}
	return map;
}


void
WalletBridge::_HandleResult(int request, const WalletResult& result)
{
	int flow = request >> kFlowShift;
	request &= (1 << kFlowShift) - 1;
	if (flow != 0) {
		// the user has moved on to another link since
		if (flow != fFlow)
			return;
		_HandleFlowResult(request, result);
		return;
	}
	if (_HandleFlowResult(request, result))
		return;

	switch (request) {
		case kRequestInit:
			if (!result.ok) {
				_SetStatus(tr("The built-in wallet could not start"),
					ToQString(WalletText::ErrorExplanation(result.errorCode)),
					false);
				return;
			}
			fReady = true;
			fWalletCoreVersion = ToQString(result.result.Get("versionInfo")
				.Get("implementationSemver").AsString());
			_SetStatus(tr("No money in this wallet yet"),
				tr("Withdraw money from a bank to start."), false);
			refresh();
			// links that came while the wallet was starting
			while (!fPendingUris.isEmpty())
				openUri(fPendingUris.takeFirst());
			break;

		case kRequestBalances:
		{
			if (!result.ok) {
				_SetStatus(tr("The balance could not be read"),
					ToQString(WalletText::ErrorExplanation(result.errorCode)),
					false);
				return;
			}
			std::vector<Balance> balances;
			ParseBalances(result.result, balances);
			QVariantList list;
			for (size_t i = 0; i < balances.size(); i++) {
				const Balance& balance = balances[i];
				QVariantMap entry;
				entry["currency"] = ToQString(balance.currency);
				entry["available"] = ToQString(
					WalletText::FormatAmount(balance.available));
				entry["number"] = ToQString(
					WalletText::FormatAmountNumber(balance.available));
				QString incoming;
				if (!balance.pendingIncoming.IsZero()) {
					incoming = tr("%1 on the way").arg(ToQString(
						WalletText::FormatSignedAmount(
							balance.pendingIncoming, true)));
				}
				entry["incoming"] = incoming;
				QString outgoing;
				if (!balance.pendingOutgoing.IsZero()) {
					outgoing = tr("%1 being spent").arg(ToQString(
						WalletText::FormatSignedAmount(
							balance.pendingOutgoing, false)));
				}
				entry["outgoing"] = outgoing;
				list.append(entry);
			}
			fBalances = list;
			emit balancesChanged();
			break;
		}

		case kRequestTransactions:
			// the list is extra: when it cannot be read, the old one stays
			if (result.ok)
				_SetTransactions(result);
			break;
	}
}


void
WalletBridge::_SetTransactions(const WalletResult& result)
{
	std::vector<TransactionSummary> transactions;
	ParseTransactions(result.result, transactions);
	transactions.erase(std::remove_if(transactions.begin(),
		transactions.end(), IsHousekeeping), transactions.end());
	std::stable_sort(transactions.begin(), transactions.end(), IsNewer);
	if (transactions.size() > kRecentTransactions)
		transactions.resize(kRecentTransactions);
	fTransactions.swap(transactions);

	QVariantList list;
	for (size_t i = 0; i < fTransactions.size(); i++) {
		const TransactionSummary& transaction = fTransactions[i];
		QVariantMap entry;
		entry["id"] = ToQString(transaction.transactionId);
		entry["title"] = TitleOf(transaction);
		entry["type"] = ToQString(
			WalletText::TransactionTypeLabel(transaction.type));
		entry["amount"] = ToQString(WalletText::FormatSignedAmount(
			transaction.amountEffective, transaction.incoming));
		entry["incoming"] = transaction.incoming;
		entry["finished"] = IsFinished(transaction);
		entry["failed"] = IsFailed(transaction);
		entry["attention"] = WalletText::TransactionNeedsAttention(
			transaction);
		entry["state"] = ToQString(
			WalletText::TransactionStateLabel(transaction));
		// milliseconds for a JavaScript Date, 0 if unknown
		QDateTime time;
		if (transaction.timestamp != 0) {
			time = QDateTime::fromMSecsSinceEpoch(transaction.timestamp
				* 1000);
		}
		entry["time"] = static_cast<double>(transaction.timestamp) * 1000;
		// the list is in sections by local day
		entry["day"] = time.isValid()
			? time.toLocalTime().toString("yyyy-MM-dd") : QString();
		list.append(entry);
	}
	fTransactionList = list;
	emit transactionsChanged();
}


void
WalletBridge::_HandleNotification(int refresh)
{
	if ((refresh & (kRefreshBalances | kRefreshTransactions)) != 0)
		this->refresh();
}


void
WalletBridge::_HandleClosed(const QString& reason)
{
	fReady = false;
	fStarted = false;
	_SetStatus(tr("The built-in wallet stopped"), reason, false);
}


WalletClient::ResultHandler
WalletBridge::_Reply(int request, bool inFlow)
{
	if (inFlow)
		request |= fFlow << kFlowShift;
	return [this, request](const WalletResult& result) {
		emit _resultArrived(request, result);
	};
}


void
WalletBridge::_SetActivity(const QString& activity)
{
	if (activity == fActivity)
		return;
	fActivity = activity;
	emit activityChanged();
}


void
WalletBridge::_SetStatus(const QString& status, const QString& hint,
	bool busy)
{
	fStatus = status;
	fStatusHint = hint;
	fBusy = busy;
	emit statusChanged();
}
