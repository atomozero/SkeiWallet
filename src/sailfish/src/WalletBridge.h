/*
 * Copyright 2026, Andrea Bernardi.
 * Copyright 2026, SkeiWallet contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef WALLET_BRIDGE_H
#define WALLET_BRIDGE_H


#include <QObject>
#include <QString>
#include <QVariantList>
#include <QVariantMap>

#include <vector>

#include "WalletClient.h"
#include "WalletModels.h"


Q_DECLARE_METATYPE(WalletResult)


// The wallet as QML sees it: runs wallet-core inside the application
// (EmbeddedTransport) and turns its answers into properties. WalletClient
// calls back from its own thread; the answers are queued to the thread of
// this object before they touch any state.
class WalletBridge : public QObject {
	Q_OBJECT
	Q_PROPERTY(bool ready READ IsReady NOTIFY statusChanged)
	Q_PROPERTY(bool busy READ IsBusy NOTIFY statusChanged)
	Q_PROPERTY(QString status READ Status NOTIFY statusChanged)
	Q_PROPERTY(QString statusHint READ StatusHint NOTIFY statusChanged)
	Q_PROPERTY(QVariantList balances READ Balances NOTIFY balancesChanged)
	Q_PROPERTY(QVariantList transactions READ Transactions
		NOTIFY transactionsChanged)
	Q_PROPERTY(QString walletCoreVersion READ WalletCoreVersion
		NOTIFY statusChanged)

public:
	explicit					WalletBridge(const QString& databasePath,
									QObject* parent = NULL);
	virtual						~WalletBridge();

			bool				IsReady() const { return fReady; }
			bool				IsBusy() const { return fBusy; }
			QString				Status() const { return fStatus; }
			QString				StatusHint() const { return fStatusHint; }
			QVariantList		Balances() const { return fBalances; }
			QVariantList		Transactions() const
									{ return fTransactionList; }
			QString				WalletCoreVersion() const
									{ return fWalletCoreVersion; }

	Q_INVOKABLE	void			start();
	Q_INVOKABLE	void			refresh();
	// Everything the details page shows about one transaction; empty if
	// the list no longer has it.
	Q_INVOKABLE	QVariantMap		transaction(const QString& id) const;

signals:
			void				statusChanged();
			void				balancesChanged();
			void				transactionsChanged();

			// internal: from the client's thread to ours
			void				_resultArrived(int request,
									const WalletResult& result);
			void				_notificationArrived(int refresh);
			void				_connectionClosed(const QString& reason);

private slots:
			void				_HandleResult(int request,
									const WalletResult& result);
			void				_HandleNotification(int refresh);
			void				_HandleClosed(const QString& reason);

private:
			WalletClient::ResultHandler _Reply(int request);
			void				_SetTransactions(const WalletResult& result);
			void				_SetStatus(const QString& status,
									const QString& hint, bool busy);

private:
			QString				fDatabasePath;
			WalletClient		fClient;
			bool				fStarted;
			bool				fReady;
			bool				fBusy;
			QString				fStatus;
			QString				fStatusHint;
			QVariantList		fBalances;
			std::vector<TransactionSummary> fTransactions;
				// newest first
			QVariantList		fTransactionList;
			QString				fWalletCoreVersion;
};


#endif	// WALLET_BRIDGE_H
