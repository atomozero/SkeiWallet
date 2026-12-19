/*
 * Copyright 2026, Andrea Bernardi.
 * Copyright 2026, SkeiWallet contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include <QDBusConnection>
#include <QDBusError>
#include <QDir>
#include <QGuiApplication>
#include <QQmlContext>
#include <QQuickView>
#include <QScopedPointer>
#include <QStandardPaths>

#include <sailfishapp.h>

#include "QtTextLocale.h"
#include "WalletBridge.h"


int
main(int argc, char* argv[])
{
	QScopedPointer<QGuiApplication> application(SailfishApp::application(argc,
		argv));
	application->setOrganizationName("org.skeiwallet");
	application->setApplicationName("harbour-skeiwallet");
	application->setApplicationVersion(APP_VERSION);

	static QtTextLocale textLocale;
	SetTextLocale(&textLocale);

	// the coins live in this SQLite database, private to the application
	QString dataPath = QStandardPaths::writableLocation(
		QStandardPaths::AppDataLocation);
	QDir().mkpath(dataPath);
	WalletBridge wallet(dataPath + "/wallet.sqlite3");

	QScopedPointer<QQuickView> view(SailfishApp::createView());
	view->rootContext()->setContextProperty("wallet", &wallet);
	view->setSource(SailfishApp::pathToMainQml());
	view->show();

	// the system opens taler:// links through this service (see the
	// .desktop and .service files)
	QDBusConnection bus = QDBusConnection::sessionBus();
	if (!bus.registerObject("/org/skeiwallet/wallet", &wallet,
			QDBusConnection::ExportAllSlots)
		|| !bus.registerService("org.skeiwallet.harbour-skeiwallet")) {
		qWarning("Taler links from other applications cannot be opened: %s",
			qPrintable(bus.lastError().message()));
	}

	wallet.start();
	// a link given on the command line; opened once the wallet is ready
	QStringList arguments = application->arguments();
	for (int i = 1; i < arguments.size(); i++) {
		if (wallet.isTalerUri(arguments[i])) {
			wallet.openUri(arguments[i]);
			break;
		}
	}
	int result = application->exec();
	SetTextLocale(NULL);
	return result;
}
