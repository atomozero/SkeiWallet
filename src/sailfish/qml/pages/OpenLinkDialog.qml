/*
 * Copyright 2026, Andrea Bernardi.
 * Copyright 2026, SkeiWallet contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */

import QtQuick 2.0
import Sailfish.Silica 1.0

// A taler:// link typed or pasted by the user; one on the clipboard is
// filled in.
Dialog {
    id: dialog
    allowedOrientations: Orientation.All

    canAccept: wallet.isTalerUri(field.text)
    onAccepted: wallet.openUri(field.text)

    SilicaFlickable {
        anchors.fill: parent
        contentHeight: column.height

        Column {
            id: column
            width: parent.width

            DialogHeader {
                acceptText: qsTr("Open")
            }

            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * x
                wrapMode: Text.Wrap
                color: Theme.highlightColor
                text: qsTr("Shops, banks and people give Taler links to pay, "
                    + "withdraw or receive money. They start with "
                    + "\"taler://\".")
            }

            Item {
                width: 1
                height: Theme.paddingLarge
            }

            TextArea {
                id: field
                width: parent.width
                label: qsTr("Taler link")
                placeholderText: "taler://…"
                inputMethodHints: Qt.ImhNoAutoUppercase | Qt.ImhNoPredictiveText
                    | Qt.ImhUrlCharactersOnly
                text: wallet.isTalerUri(Clipboard.text) ? Clipboard.text.trim()
                    : ""
            }

            Button {
                anchors.horizontalCenter: parent.horizontalCenter
                text: qsTr("Paste")
                enabled: Clipboard.hasText
                onClicked: field.text = Clipboard.text.trim()
            }
        }
    }
}
