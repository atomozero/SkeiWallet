/*
 * Copyright 2026, Andrea Bernardi.
 * Copyright 2026, SkeiWallet contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */

import QtQuick 2.0
import Sailfish.Silica 1.0

// The last check of a withdrawal started at the bank, from
// wallet.withdrawalReady.
Dialog {
    id: dialog
    allowedOrientations: Orientation.All

    property var withdrawal

    onAccepted: wallet.confirmWithdrawal()
    onRejected: wallet.cancelWithdrawal()

    SilicaFlickable {
        anchors.fill: parent
        contentHeight: column.height + Theme.paddingLarge

        Column {
            id: column
            width: parent.width

            DialogHeader {
                acceptText: dialog.withdrawal.button
                cancelText: qsTr("Cancel")
            }

            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * x
                wrapMode: Text.Wrap
                color: Theme.highlightColor
                text: qsTr("Your bank will transfer this amount to the "
                    + "exchange, which then issues the corresponding coins "
                    + "to this wallet.")
            }

            Item {
                width: 1
                height: Theme.paddingLarge
            }

            DetailItem {
                label: qsTr("Exchange")
                value: dialog.withdrawal.exchange
            }
            DetailItem {
                visible: dialog.withdrawal.wireFee.length > 0
                label: qsTr("Bank transfer fee")
                value: dialog.withdrawal.wireFee
            }
            DetailItem {
                label: qsTr("Amount")
                value: dialog.withdrawal.amount
            }

            Item {
                width: 1
                height: Theme.paddingLarge
            }

            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * x
                wrapMode: Text.Wrap
                font.pixelSize: Theme.fontSizeSmall
                color: Theme.secondaryHighlightColor
                text: qsTr("The exchange may keep a small fee: the amount "
                    + "credited is shown in the transaction once it is "
                    + "complete.")
            }
        }

        VerticalScrollDecorator { }
    }
}
