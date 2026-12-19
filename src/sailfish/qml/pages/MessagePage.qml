/*
 * Copyright 2026, Andrea Bernardi.
 * Copyright 2026, SkeiWallet contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */

import QtQuick 2.0
import Sailfish.Silica 1.0

// Something the user should read: why a link could not be opened, or what
// to do next.
Page {
    id: page
    allowedOrientations: Orientation.All

    property string title
    property string text

    SilicaFlickable {
        anchors.fill: parent
        contentHeight: column.height + Theme.paddingLarge

        Column {
            id: column
            width: parent.width

            PageHeader {
                title: page.title
            }

            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * x
                wrapMode: Text.Wrap
                text: page.text
                color: Theme.highlightColor
                font.pixelSize: Theme.fontSizeMedium
            }
        }

        VerticalScrollDecorator { }
    }
}
