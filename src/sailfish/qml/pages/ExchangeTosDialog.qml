/*
 * Copyright 2026, Andrea Bernardi.
 * Copyright 2026, SkeiWallet contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */

import QtQuick 2.0
import Sailfish.Silica 1.0

// The terms of service of an exchange used for the first time, from
// wallet.exchangeTos. Declining them cancels the withdrawal.
Dialog {
    id: dialog
    allowedOrientations: Orientation.All

    property var terms

    onAccepted: wallet.acceptTos()
    onRejected: wallet.cancelWithdrawal()

    SilicaFlickable {
        anchors.fill: parent
        contentHeight: column.height + Theme.paddingLarge

        Column {
            id: column
            width: parent.width

            DialogHeader {
                acceptText: qsTr("Accept")
                cancelText: qsTr("Decline")
            }

            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * x
                wrapMode: Text.Wrap
                color: Theme.highlightColor
                text: dialog.terms.intro
            }

            SectionHeader {
                text: qsTr("Terms of service")
            }

            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * x
                wrapMode: Text.Wrap
                textFormat: Text.StyledText
                font.pixelSize: Theme.fontSizeExtraSmall
                color: Theme.secondaryColor
                text: dialog.terms.content
            }
        }

        VerticalScrollDecorator { }
    }
}
