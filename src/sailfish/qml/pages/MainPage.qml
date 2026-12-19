/*
 * Copyright 2026, Andrea Bernardi.
 * Copyright 2026, SkeiWallet contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */

import QtQuick 2.0
import Sailfish.Silica 1.0

Page {
    allowedOrientations: Orientation.All

    SilicaListView {
        id: list
        anchors.fill: parent
        model: wallet.balances

        PullDownMenu {
            busy: wallet.busy
            MenuItem {
                text: qsTr("Refresh")
                enabled: wallet.ready
                onClicked: wallet.refresh()
            }
        }

        header: PageHeader {
            title: "SkeiWallet"
            description: qsTr("Available balance")
        }

        delegate: ListItem {
            contentHeight: column.height + 2 * Theme.paddingMedium

            Column {
                id: column
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * x
                anchors.verticalCenter: parent.verticalCenter

                Label {
                    width: parent.width
                    text: modelData.available
                    font.pixelSize: Theme.fontSizeExtraLarge
                    color: Theme.highlightColor
                    truncationMode: TruncationMode.Fade
                }
                Label {
                    width: parent.width
                    visible: text.length > 0
                    text: modelData.incoming
                    font.pixelSize: Theme.fontSizeSmall
                    color: Theme.secondaryColor
                    wrapMode: Text.Wrap
                }
            }
        }

        ViewPlaceholder {
            enabled: list.count === 0 && !wallet.busy
            text: wallet.status
            hintText: wallet.statusHint
        }

        BusyIndicator {
            anchors.centerIn: parent
            size: BusyIndicatorSize.Large
            running: wallet.busy
        }

        VerticalScrollDecorator { }
    }
}
