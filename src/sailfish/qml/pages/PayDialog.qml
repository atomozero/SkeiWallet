/*
 * Copyright 2026, Andrea Bernardi.
 * Copyright 2026, SkeiWallet contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */

import QtQuick 2.0
import Sailfish.Silica 1.0

// An order to pay, from wallet.payOffer: the price and fees, or the ways
// to pay the merchant offers. Declining it cancels the order in the wallet.
Dialog {
    id: dialog
    allowedOrientations: Orientation.All

    property var offer
    property int selected: offer.defaultChoice >= 0 ? offer.defaultChoice : 0
    readonly property var choice: offer.choices[selected]
    readonly property bool _several: offer.choices.length > 1

    canAccept: choice !== undefined && choice.payable
    onAccepted: wallet.confirmPay(offer.transactionId, choice.index,
        choice.total)
    onRejected: wallet.cancelTransaction(offer.transactionId)

    SilicaFlickable {
        anchors.fill: parent
        contentHeight: column.height + Theme.paddingLarge

        Column {
            id: column
            width: parent.width

            DialogHeader {
                acceptText: dialog.choice && dialog.choice.payable
                    ? dialog.choice.button : qsTr("Pay")
                cancelText: qsTr("Cancel")
            }

            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * x
                wrapMode: Text.Wrap
                color: Theme.highlightColor
                text: dialog.offer.intro
            }

            Item {
                width: 1
                height: Theme.paddingLarge
            }

            DetailItem {
                label: qsTr("Merchant")
                value: dialog.offer.merchant
            }
            DetailItem {
                visible: dialog.offer.summary.length > 0
                label: qsTr("Order")
                value: dialog.offer.summary
            }

            // one way to pay: what it costs
            Repeater {
                model: dialog._several ? [] : dialog.offer.details

                DetailItem {
                    label: modelData.label
                    value: modelData.value
                }
            }

            // several: one to choose
            SectionHeader {
                visible: dialog._several
                text: qsTr("Choose how to pay")
            }
            Repeater {
                model: dialog._several ? dialog.offer.choices : []

                TextSwitch {
                    automaticCheck: false
                    checked: index === dialog.selected
                    enabled: modelData.payable
                    text: modelData.name + " · " + modelData.amount
                    description: modelData.about
                    onClicked: dialog.selected = index
                }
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
                text: dialog.offer.note
            }
        }

        VerticalScrollDecorator { }
    }
}
