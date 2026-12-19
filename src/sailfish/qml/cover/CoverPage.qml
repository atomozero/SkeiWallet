/*
 * Copyright 2026, Andrea Bernardi.
 * Copyright 2026, SkeiWallet contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */

import QtQuick 2.0
import Sailfish.Silica 1.0

CoverBackground {
    Column {
        anchors.centerIn: parent
        width: parent.width - 2 * Theme.paddingLarge
        spacing: Theme.paddingSmall

        Label {
            width: parent.width
            horizontalAlignment: Text.AlignHCenter
            text: "SkeiWallet"
            color: Theme.secondaryColor
        }
        Repeater {
            model: wallet.balances
            Label {
                width: parent.width
                horizontalAlignment: Text.AlignHCenter
                text: modelData.available
                color: Theme.highlightColor
                fontSizeMode: Text.HorizontalFit
                font.pixelSize: Theme.fontSizeLarge
            }
        }
    }
}
