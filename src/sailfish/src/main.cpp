/*
 * Copyright 2026, Andrea Bernardi.
 * Copyright 2026, SkeiWallet contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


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

	wallet.start();
	int result = application->exec();
	SetTextLocale(NULL);
	return result;
}
