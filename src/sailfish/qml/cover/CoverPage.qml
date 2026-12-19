/*
 * Copyright 2026, Andrea Bernardi.
 * Copyright 2026, SkeiWallet contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */

import QtQuick 2.0
import Sailfish.Silica 1.0

CoverBackground {
    Image {
        anchors {
            horizontalCenter: parent.horizontalCenter
            top: parent.top
            topMargin: Theme.paddingLarge
        }
        width: Theme.iconSizeMedium
        height: width
        sourceSize { width: width; height: height }
        opacity: Theme.opacityHigh
        source: "/usr/share/icons/hicolor/86x86/apps/harbour-skeiwallet.png"
    }

    Column {
        anchors.centerIn: parent
        width: parent.width - 2 * Theme.paddingLarge
        spacing: Theme.paddingMedium

        Repeater {
            model: wallet.balances

            Column {
                width: parent.width

                Label {
                    width: parent.width
                    horizontalAlignment: Text.AlignHCenter
                    text: modelData.number
                    color: Theme.highlightColor
                    font.family: Theme.fontFamilyHeading
                    font.pixelSize: wallet.balances.length > 1
                        ? Theme.fontSizeLarge : Theme.fontSizeHuge
                    fontSizeMode: Text.HorizontalFit
                    minimumPixelSize: Theme.fontSizeSmall
                }
                Label {
                    width: parent.width
                    horizontalAlignment: Text.AlignHCenter
                    text: modelData.currency
                    color: Theme.secondaryHighlightColor
                    font.pixelSize: Theme.fontSizeSmall
                }
            }
        }

        Label {
            width: parent.width
            visible: wallet.balances.length === 0
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.Wrap
            text: wallet.status
            color: Theme.secondaryColor
            font.pixelSize: Theme.fontSizeSmall
        }
    }

    CoverActionList {
        enabled: wallet.ready

        CoverAction {
            iconSource: "image://theme/icon-cover-refresh"
            onTriggered: wallet.refresh()
        }
    }
}
