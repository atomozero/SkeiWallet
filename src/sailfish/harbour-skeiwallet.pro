# SkeiWallet for Sailfish OS (prototype).
#
# libtalerwalletcore (quickjs-tart, AGPL-3.0-or-later) is not part of this
# repository: build it for the same target and give its tree with
#   qmake QTART=<quickjs-tart tree> [QTART_BUILD=<its build directory>]
# or with the environment variables QTART and QTART_BUILD.
# The resulting package contains it, and is distributed under the AGPL.

TARGET = harbour-skeiwallet
CONFIG += sailfishapp c++11

isEmpty(QTART): QTART = $$(QTART)
isEmpty(QTART): error("Give the quickjs-tart tree: qmake QTART=<path>")
isEmpty(QTART_BUILD): QTART_BUILD = $$(QTART_BUILD)
isEmpty(QTART_BUILD): QTART_BUILD = $$QTART/build

CORE = $$PWD/../core
INCLUDEPATH += $$CORE $$QTART
DEFINES += EW_WITH_EMBEDDED
isEmpty(VERSION): VERSION = 0.2
DEFINES += APP_VERSION=\\\"$$VERSION\\\"

SOURCES += \
	src/main.cpp \
	src/QtTextLocale.cpp \
	src/WalletBridge.cpp \
	$$CORE/Amount.cpp \
	$$CORE/EmbeddedTransport.cpp \
	$$CORE/JsonValue.cpp \
	$$CORE/Notifications.cpp \
	$$CORE/Payto.cpp \
	$$CORE/TalerUri.cpp \
	$$CORE/TextLocale.cpp \
	$$CORE/WalletClient.cpp \
	$$CORE/WalletModels.cpp \
	$$CORE/WalletText.cpp

HEADERS += \
	src/QtTextLocale.h \
	src/WalletBridge.h

# wallet-core runs inside the application, from its private library folder
LIBS += -L$$QTART_BUILD -ltalerwalletcore -lpthread
QMAKE_LFLAGS += -Wl,-rpath,/usr/share/$${TARGET}/lib
walletcore.files = $$QTART_BUILD/libtalerwalletcore.so
walletcore.path = /usr/share/$${TARGET}/lib
INSTALLS += walletcore

DISTFILES += \
	qml/harbour-skeiwallet.qml \
	qml/pages/AboutPage.qml \
	qml/pages/MainPage.qml \
	qml/pages/TransactionItem.qml \
	qml/pages/TransactionPage.qml \
	qml/cover/CoverPage.qml \
	rpm/harbour-skeiwallet.spec \
	harbour-skeiwallet.desktop

SAILFISHAPP_ICONS = 86x86 108x108 128x128 172x172
