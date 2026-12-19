/*
 * Copyright 2026, Andrea Bernardi.
 * Copyright 2026, SkeiWallet contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */

import QtQuick 2.0
import Sailfish.Silica 1.0

Page {
    allowedOrientations: Orientation.All

    SilicaFlickable {
        anchors.fill: parent
        contentHeight: column.height + Theme.paddingLarge

        Column {
            id: column
            width: parent.width
            spacing: Theme.paddingMedium

            PageHeader {
                title: qsTr("About")
            }

            Image {
                anchors.horizontalCenter: parent.horizontalCenter
                width: Theme.iconSizeExtraLarge
                height: width
                sourceSize { width: width; height: height }
                source: "/usr/share/icons/hicolor/172x172/apps/harbour-skeiwallet.png"
            }

            Label {
                width: parent.width
                horizontalAlignment: Text.AlignHCenter
                text: "SkeiWallet"
                font.pixelSize: Theme.fontSizeExtraLarge
                font.family: Theme.fontFamilyHeading
                color: Theme.highlightColor
            }

            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * x
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.Wrap
                text: qsTr("A wallet for GNU Taler: pay online with digital cash, privately.")
                font.pixelSize: Theme.fontSizeSmall
                color: Theme.secondaryHighlightColor
            }

            Column {
                width: parent.width

                DetailItem {
                    label: qsTr("Version")
                    value: Qt.application.version
                }
                DetailItem {
                    label: qsTr("Wallet engine")
                    value: wallet.walletCoreVersion.length > 0
                        ? "wallet-core " + wallet.walletCoreVersion : "–"
                }
                DetailItem {
                    label: qsTr("Licence")
                    value: qsTr("MIT; wallet-core AGPL 3.0 or later")
                }
            }

            Button {
                anchors.horizontalCenter: parent.horizontalCenter
                text: qsTr("Source code")
                onClicked: Qt.openUrlExternally(
                    "https://github.com/atomozero/SkeiWallet")
            }
        }

        VerticalScrollDecorator { }
    }
}
