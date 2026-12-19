/*
 * Copyright 2026, Andrea Bernardi.
 * Copyright 2026, SkeiWallet contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */

import QtQuick 2.0
import Sailfish.Silica 1.0

// The bank leaves the amount to the wallet, from wallet.withdrawalAmount.
Dialog {
    id: dialog
    allowedOrientations: Orientation.All

    property var withdrawal
    readonly property string _error: wallet.withdrawalAmountError(field.text)

    canAccept: _error.length === 0
    onAccepted: wallet.setWithdrawalAmount(field.text)
    onRejected: wallet.cancelWithdrawal()

    SilicaFlickable {
        anchors.fill: parent
        contentHeight: column.height + Theme.paddingLarge

        Column {
            id: column
            width: parent.width

            DialogHeader {
                acceptText: qsTr("Continue")
                cancelText: qsTr("Cancel")
            }

            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * x
                wrapMode: Text.Wrap
                color: Theme.highlightColor
                text: qsTr("How much do you want to withdraw from your bank?")
            }

            Item {
                width: 1
                height: Theme.paddingLarge
            }

            TextField {
                id: field
                width: parent.width
                label: dialog.withdrawal.currency
                placeholderText: qsTr("Amount in %1")
                    .arg(dialog.withdrawal.currency)
                text: dialog.withdrawal.amount
                inputMethodHints: Qt.ImhFormattedNumbersOnly
                errorHighlight: text.length > 0 && dialog._error.length > 0
                description: text.length > 0 ? dialog._error
                    : dialog.withdrawal.limits
                EnterKey.enabled: dialog.canAccept
                EnterKey.iconSource: "image://theme/icon-m-enter-accept"
                EnterKey.onClicked: dialog.accept()
                Component.onCompleted: forceActiveFocus()
            }
        }
    }
}
