/*
 * Copyright 2026, Andrea Bernardi.
 * Copyright 2026, SkeiWallet contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */

import QtQuick 2.0
import Sailfish.Silica 1.0

// One line of the history: what kind of transaction, when, and how much
// money came in or went out. The model has the fields of an entry of
// wallet.transactions.
ListItem {
    id: item
    contentHeight: Theme.itemSizeMedium

    readonly property bool _muted: model.failed

    HighlightImage {
        id: icon
        x: Theme.horizontalPageMargin
        anchors.verticalCenter: parent.verticalCenter
        highlighted: item.highlighted
        opacity: item._muted ? Theme.opacityLow : 1.0
        color: model.attention ? Theme.errorColor
            : model.incoming ? Theme.highlightColor : Theme.primaryColor
        source: model.attention ? "image://theme/icon-m-warning"
            : !model.finished && !model.failed
                ? "image://theme/icon-m-clock"
            : model.incoming ? "image://theme/icon-m-down"
            : "image://theme/icon-m-up"
    }

    Column {
        anchors {
            left: icon.right
            leftMargin: Theme.paddingMedium
            right: amount.left
            rightMargin: Theme.paddingMedium
            verticalCenter: parent.verticalCenter
        }

        Label {
            width: parent.width
            text: model.title
            truncationMode: TruncationMode.Fade
            color: item.highlighted ? Theme.highlightColor : Theme.primaryColor
            opacity: item._muted ? Theme.opacityHigh : 1.0
        }
        Label {
            width: parent.width
            truncationMode: TruncationMode.Fade
            font.pixelSize: Theme.fontSizeExtraSmall
            color: model.attention ? Theme.errorColor
                : item.highlighted ? Theme.secondaryHighlightColor
                : Theme.secondaryColor
            text: {
                var parts = []
                if (model.time > 0)
                    parts.push(Format.formatDate(new Date(model.time),
                        Formatter.TimeValue))
                parts.push(model.finished ? model.type : model.state)
                return parts.join(" · ")
            }
        }
    }

    Label {
        id: amount
        anchors {
            right: parent.right
            rightMargin: Theme.horizontalPageMargin
            verticalCenter: parent.verticalCenter
        }
        text: model.amount
        font.strikeout: item._muted
        color: item._muted ? Theme.secondaryColor
            : model.incoming ? Theme.highlightColor
            : item.highlighted ? Theme.highlightColor : Theme.primaryColor
    }
}
