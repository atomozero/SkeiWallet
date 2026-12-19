/*
 * Copyright 2026, Andrea Bernardi.
 * Copyright 2026, SkeiWallet contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */

import QtQuick 2.0
import Sailfish.Silica 1.0
import "pages"

ApplicationWindow {
    id: app
    initialPage: Component { MainPage { } }
    cover: Qt.resolvedUrl("cover/CoverPage.qml")
    allowedOrientations: defaultAllowedOrientations

    // the questions of a link (paying, withdrawing) come as signals of the
    // wallet: each one opens a page over whatever is shown
    function _show(page, properties) {
        pageStack.completeAnimation()
        pageStack.push(Qt.resolvedUrl(page), properties)
    }

    Notice {
        id: notice
        duration: Notice.Long
    }

    Connections {
        target: wallet
        onRaiseRequested: app.activate()
        onMessage: app._show("pages/MessagePage.qml",
            { title: title, text: text })
        onNotice: {
            notice.text = text
            notice.show()
        }
        onPayOffer: app._show("pages/PayDialog.qml", { offer: offer })
        onWithdrawalExchanges: app._show("pages/WithdrawExchangeDialog.qml",
            { withdrawal: withdrawal })
        onWithdrawalAmount: app._show("pages/WithdrawAmountDialog.qml",
            { withdrawal: withdrawal })
        onExchangeTos: app._show("pages/ExchangeTosDialog.qml",
            { terms: terms })
        onWithdrawalReady: app._show("pages/WithdrawDialog.qml",
            { withdrawal: withdrawal })
    }
}
