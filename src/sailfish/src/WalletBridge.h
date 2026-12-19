/*
 * Copyright 2026, Andrea Bernardi.
 * Copyright 2026, SkeiWallet contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef WALLET_BRIDGE_H
#define WALLET_BRIDGE_H


#include <QObject>
#include <QString>
#include <QStringList>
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
//
// A taler:// link starts a flow (paying, withdrawing): the bridge asks
// wallet-core, then emits a signal for each question to the user; QML
// shows a dialog and calls back with the answer. One flow runs at a time:
// answers to an older one are dropped.
class WalletBridge : public QObject {
	Q_OBJECT
	// what other applications call to open a link (see openUrls)
	Q_CLASSINFO("D-Bus Interface", "org.skeiwallet.wallet")
	Q_PROPERTY(bool ready READ IsReady NOTIFY statusChanged)
	Q_PROPERTY(bool busy READ IsBusy NOTIFY statusChanged)
	Q_PROPERTY(QString status READ Status NOTIFY statusChanged)
	Q_PROPERTY(QString statusHint READ StatusHint NOTIFY statusChanged)
	Q_PROPERTY(QVariantList balances READ Balances NOTIFY balancesChanged)
	Q_PROPERTY(QVariantList transactions READ Transactions
		NOTIFY transactionsChanged)
	Q_PROPERTY(QString walletCoreVersion READ WalletCoreVersion
		NOTIFY statusChanged)
	Q_PROPERTY(QString activity READ Activity NOTIFY activityChanged)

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
			QString				Activity() const { return fActivity; }
				// what the wallet is doing for the user, empty if nothing

	Q_INVOKABLE	void			start();
	Q_INVOKABLE	void			refresh();
	// Everything the details page shows about one transaction; empty if
	// the list no longer has it.
	Q_INVOKABLE	QVariantMap		transaction(const QString& id) const;

	// links
	Q_INVOKABLE	bool			isTalerUri(const QString& text) const;
	Q_INVOKABLE	void			openUri(const QString& text);
	// Aborts, or deletes, a transaction the user declined.
	Q_INVOKABLE	void			cancelTransaction(const QString& transactionId);

	// payment: choiceIndex is -1 for an order without choices
	Q_INVOKABLE	void			confirmPay(const QString& transactionId,
									int choiceIndex,
									const QString& expectedTotal);

	// withdrawal started at the bank
	Q_INVOKABLE	void			chooseWithdrawalExchange(
									const QString& exchange);
	// What is wrong with the amount typed, empty if it can be withdrawn.
	Q_INVOKABLE	QString			withdrawalAmountError(
									const QString& text) const;
	Q_INVOKABLE	void			setWithdrawalAmount(const QString& text);
	Q_INVOKABLE	void			acceptTos();
	Q_INVOKABLE	void			confirmWithdrawal();
	Q_INVOKABLE	void			cancelWithdrawal();

signals:
			void				statusChanged();
			void				balancesChanged();
			void				transactionsChanged();
			void				activityChanged();

			// a link arrived from another application: show the window
			void				raiseRequested();
			// something the user should read; a page of its own
			void				message(const QString& title,
									const QString& text);
			// a short notice that something was done
			void				notice(const QString& text);

			// the questions of a flow
			void				payOffer(const QVariantMap& offer);
			void				withdrawalExchanges(
									const QVariantMap& withdrawal);
			void				withdrawalAmount(const QVariantMap& withdrawal);
			void				exchangeTos(const QVariantMap& terms);
			void				withdrawalReady(const QVariantMap& withdrawal);

			// internal: from the client's thread to ours
			void				_resultArrived(int request,
									const WalletResult& result);
			void				_notificationArrived(int refresh);
			void				_connectionClosed(const QString& reason);

public slots:
			// from another application (D-Bus): opens the first Taler link
			void				openUrls(const QStringList& urls);

private slots:
			void				_HandleResult(int request,
									const WalletResult& result);
			void				_HandleNotification(int refresh);
			void				_HandleClosed(const QString& reason);

private:
	enum {
		kRequestInit = 1,
		kRequestBalances,
		kRequestTransactions,
		kRequestCancelLookup,
		kRequestCancel,
		kRequestRefund,
		kRequestAddExchange,
		kRequestPreparePay,
		kRequestPayDetails,
		kRequestPayChoices,
		kRequestConfirmPay,
		kRequestPrepareWithdrawal,
		kRequestWithdrawalTos,
		kRequestAcceptTos,
		kRequestConfirmWithdrawal
	};
	// requests of a flow carry its number above these bits
	static const int	kFlowShift = 8;

			WalletClient::ResultHandler _Reply(int request,
									bool inFlow = false);
			void				_SetTransactions(const WalletResult& result);
			void				_SetStatus(const QString& status,
									const QString& hint, bool busy);
			void				_SetActivity(const QString& activity);

			// WalletFlows.cpp
			bool				_HandleFlowResult(int request,
									const WalletResult& result);
			void				_FlowFailed(int request,
									const WalletResult& result);
			void				_LoadPayDetails();
			void				_HandlePayDetails(const JsonValue& transaction,
									const JsonValue& choices);
			void				_HandlePrepareWithdrawal(
									const JsonValue& result);
			void				_ContinueWithdrawal();
			void				_CheckWithdrawalTos();
			void				_AskConfirmWithdrawal();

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
			QString				fActivity;
			QStringList			fPendingUris;
				// opened before the wallet was ready

			int					fFlow;
				// the number of the current flow
			std::string			fPayTransactionId;
			std::string			fPayStatus;
				// from preparePayForUri: whether the balance suffices
			int					fPayAttempt;
			JsonValue			fPayTransaction;
			BankWithdrawal		fWithdrawal;
			std::string			fWithdrawalAmount;
				// AmountString chosen for fWithdrawal
};


#endif	// WALLET_BRIDGE_H
