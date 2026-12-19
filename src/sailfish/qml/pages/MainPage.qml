/*
 * Copyright 2026, Andrea Bernardi.
 * Copyright 2026, SkeiWallet contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */

import QtQuick 2.0
import Sailfish.Silica 1.0

Page {
    id: page
    allowedOrientations: Orientation.All

    // a ListModel, not the array itself: sections need named roles
    ListModel {
        id: history
    }

    // the balance stays in sight until the user scrolls
    property bool _userScrolled: false

    function _showTop() {
        topTimer.restart()
    }

    // after the list has laid out what changed
    Timer {
        id: topTimer
        interval: 0
        onTriggered: {
            if (!page._userScrolled)
                list.positionViewAtBeginning()
        }
    }

    function _fillHistory() {
        history.clear()
        var transactions = wallet.transactions
        for (var i = 0; i < transactions.length; i++)
            history.append(transactions[i])
        _showTop()
    }

    Connections {
        target: wallet
        onTransactionsChanged: page._fillHistory()
    }

    Component.onCompleted: _fillHistory()

    SilicaListView {
        id: list
        anchors.fill: parent
        model: history
        // a drag by the user, not the pulley menu's hint
        onDraggingChanged: {
            if (dragging)
                page._userScrolled = true
        }

        PullDownMenu {
            busy: wallet.busy || wallet.activity.length > 0
            MenuItem {
                text: qsTr("About SkeiWallet")
                onClicked: pageStack.push(Qt.resolvedUrl("AboutPage.qml"))
            }
            MenuItem {
                text: qsTr("Refresh")
                enabled: wallet.ready
                onClicked: wallet.refresh()
            }
            MenuItem {
                text: qsTr("Open Taler link")
                onClicked: pageStack.push(Qt.resolvedUrl("OpenLinkDialog.qml"))
            }
        }

        header: Column {
            width: list.width

            PageHeader {
                title: "SkeiWallet"
                // what the wallet is doing for a link
                description: wallet.activity
            }

            // one block per currency: the money that can be spent now
            Repeater {
                model: wallet.balances

                Column {
                    width: parent.width
                    spacing: Theme.paddingSmall

                    Label {
                        x: Theme.horizontalPageMargin
                        width: parent.width - 2 * x
                        horizontalAlignment: Text.AlignHCenter
                        text: modelData.number
                        color: Theme.highlightColor
                        font.pixelSize: Theme.fontSizeHuge * 1.4
                        font.family: Theme.fontFamilyHeading
                        fontSizeMode: Text.HorizontalFit
                        minimumPixelSize: Theme.fontSizeLarge
                    }
                    Label {
                        width: parent.width
                        horizontalAlignment: Text.AlignHCenter
                        text: modelData.currency
                        color: Theme.secondaryHighlightColor
                        font.pixelSize: Theme.fontSizeLarge
                        font.letterSpacing: Theme.paddingSmall / 2
                    }
                    Label {
                        x: Theme.horizontalPageMargin
                        width: parent.width - 2 * x
                        horizontalAlignment: Text.AlignHCenter
                        visible: text.length > 0
                        text: [modelData.incoming, modelData.outgoing]
                            .filter(function(line) { return line.length > 0 })
                            .join("\n")
                        color: Theme.secondaryColor
                        font.pixelSize: Theme.fontSizeSmall
                        wrapMode: Text.Wrap
                    }
                    Item {
                        width: 1
                        height: Theme.paddingLarge
                    }
                }
            }

            Item {
                width: parent.width
                height: Theme.paddingLarge
                visible: wallet.balances.length > 0
            }
        }

        section.property: "day"
        section.delegate: SectionHeader {
            x: Theme.horizontalPageMargin
            width: list.width - 2 * x
            text: {
                if (section.length === 0)
                    return qsTr("Date unknown")
                var parts = section.split("-")
                var day = new Date(parts[0], parts[1] - 1, parts[2])
                var today = new Date()
                today.setHours(0, 0, 0, 0)
                var days = Math.round((today - day) / 86400000)
                if (days === 0)
                    return qsTr("Today")
                if (days === 1)
                    return qsTr("Yesterday")
                return Format.formatDate(day, Formatter.DateMedium)
            }
        }

        delegate: TransactionItem {
            onClicked: pageStack.push(Qt.resolvedUrl("TransactionPage.qml"),
                { transactionId: model.id })
        }

        ViewPlaceholder {
            enabled: list.count === 0 && wallet.balances.length === 0
                && !wallet.busy
            text: wallet.status
            hintText: wallet.statusHint
        }

        BusyIndicator {
            anchors.centerIn: parent
            size: BusyIndicatorSize.Large
            running: wallet.busy && list.count === 0
        }

        VerticalScrollDecorator { }
    }
}
