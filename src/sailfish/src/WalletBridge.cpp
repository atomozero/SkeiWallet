/*
 * Copyright 2026, Andrea Bernardi.
 * Copyright 2026, SkeiWallet contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "WalletBridge.h"

#include <QVariantMap>

#include <vector>

#include "EmbeddedTransport.h"
#include "Notifications.h"
#include "WalletModels.h"
#include "WalletText.h"


enum {
	kRequestInit,
	kRequestBalances
};


static QString
ToQString(const std::string& text)
{
	return QString::fromUtf8(text.c_str(), static_cast<int>(text.length()));
}


WalletBridge::WalletBridge(const QString& databasePath, QObject* parent)
	:
	QObject(parent),
	fDatabasePath(databasePath),
	fStarted(false),
	fReady(false),
	fBusy(false)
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
	if (fReady)
		fClient.GetBalances(_Reply(kRequestBalances));
}


void
WalletBridge::_HandleResult(int request, const WalletResult& result)
{
	switch (request) {
		case kRequestInit:
			if (!result.ok) {
				_SetStatus(tr("The built-in wallet could not start"),
					ToQString(WalletText::ErrorExplanation(result.errorCode)),
					false);
				return;
			}
			fReady = true;
			_SetStatus(tr("No money in this wallet yet"),
				tr("Withdraw money from a bank to start."), false);
			refresh();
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
				QString incoming;
				if (!balance.pendingIncoming.IsZero()) {
					incoming = tr("Incoming: %1").arg(ToQString(
						WalletText::FormatAmount(balance.pendingIncoming)));
				}
				entry["incoming"] = incoming;
				list.append(entry);
			}
			fBalances = list;
			emit balancesChanged();
			break;
		}
	}
}


void
WalletBridge::_HandleNotification(int refresh)
{
	if ((refresh & kRefreshBalances) != 0)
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
WalletBridge::_Reply(int request)
{
	return [this, request](const WalletResult& result) {
		emit _resultArrived(request, result);
	};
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
