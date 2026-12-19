/*
 * Copyright 2026, Andrea Bernardi.
 * Copyright 2026, SkeiWallet contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */

import QtQuick 2.0
import Sailfish.Silica 1.0

// Everything about one transaction.
Page {
    id: page
    allowedOrientations: Orientation.All

    property string transactionId
    property var transaction: wallet.transaction(transactionId)

    Connections {
        target: wallet
        onTransactionsChanged: {
            var updated = wallet.transaction(page.transactionId)
            if (updated.title !== undefined)
                page.transaction = updated
        }
    }

    SilicaFlickable {
        anchors.fill: parent
        contentHeight: column.height + Theme.paddingLarge

        Column {
            id: column
            width: parent.width

            PageHeader {
                title: page.transaction.type || ""
            }

            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * x
                horizontalAlignment: Text.AlignHCenter
                text: page.transaction.amount || ""
                font.pixelSize: Theme.fontSizeHuge
                font.family: Theme.fontFamilyHeading
                font.strikeout: page.transaction.failed === true
                fontSizeMode: Text.HorizontalFit
                minimumPixelSize: Theme.fontSizeLarge
                color: page.transaction.failed ? Theme.secondaryColor
                    : Theme.highlightColor
            }

            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * x
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.Wrap
                text: page.transaction.title || ""
                color: Theme.secondaryHighlightColor
                font.pixelSize: Theme.fontSizeMedium
            }

            Item {
                width: 1
                height: Theme.paddingLarge
            }

            // what is wrong, and what the user can do about it
            Rectangle {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * x
                height: problem.height + 2 * Theme.paddingMedium
                visible: (page.transaction.problem || "").length > 0
                radius: Theme.paddingSmall
                color: Theme.rgba(page.transaction.attention ? Theme.errorColor
                    : Theme.highlightBackgroundColor, Theme.opacityFaint)

                Label {
                    id: problem
                    x: Theme.paddingMedium
                    width: parent.width - 2 * x
                    anchors.verticalCenter: parent.verticalCenter
                    wrapMode: Text.Wrap
                    text: page.transaction.problem || ""
                    font.pixelSize: Theme.fontSizeSmall
                    color: Theme.highlightColor
                }
            }

            SectionHeader {
                text: qsTr("Details")
            }

            Repeater {
                model: page.transaction.details || []

                DetailItem {
                    label: modelData.label
                    value: modelData.value
                }
            }
        }

        VerticalScrollDecorator { }
    }
}
