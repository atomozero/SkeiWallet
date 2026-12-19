/*
 * Copyright 2026, Andrea Bernardi.
 * Copyright 2026, SkeiWallet contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */

import QtQuick 2.0
import Sailfish.Silica 1.0

// The bank leaves it to the user which exchange issues the coins, from
// wallet.withdrawalExchanges.
Dialog {
    id: dialog
    allowedOrientations: Orientation.All

    property var withdrawal
    property int selected: withdrawal.proposed

    onAccepted: wallet.chooseWithdrawalExchange(
        withdrawal.exchanges[selected].url)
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
                text: qsTr("Your bank leaves it to you which exchange issues "
                    + "the coins. The coins can be spent wherever that "
                    + "exchange is accepted; its terms and fees come next.")
            }

            DetailItem {
                label: qsTr("Withdrawal")
                value: dialog.withdrawal.amount
            }

            SectionHeader {
                text: qsTr("Exchange")
            }
            Repeater {
                model: dialog.withdrawal.exchanges

                TextSwitch {
                    automaticCheck: false
                    checked: index === dialog.selected
                    text: modelData.host
                    description: modelData.proposed
                        ? qsTr("Proposed by your bank.") : ""
                    onClicked: dialog.selected = index
                }
            }
        }

        VerticalScrollDecorator { }
    }
}
