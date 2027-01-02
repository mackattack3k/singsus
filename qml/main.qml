// Shows the lyrics. src/shell.cpp sets the properties ten times a second.
import QtQuick 2.0

Item {
    id: plane
    width: 768; height: 1024

    property int safeX: 0
    property int safeY: 0
    property int safeWidth: 0
    property int safeHeight: 0
    property int freeY: 0                         // above it a banner of the unit covers the app
    property int small: 0                         // 1: the place on the home screen
    property string title: ""
    property string artist: ""
    property string time: ""
    property string details: ""
    property string message: ""                   // instead of the lines
    property string line0: ""
    property string line1: ""
    property string line2: ""
    property string line3: ""
    signal full()
    signal back()                                 // the lyrics are ahead: a line back
    signal forth()
    property int hideSong: 0                      // the settings, kept in src/settings.c
    property int parkedOnly: 0
    property int textSize: 1                      // 0 small, 1 normal, 2 big
    signal hide()
    signal parked()
    signal smaller()
    signal bigger()

    property bool settings: false                 // the page with them is open
    property bool answer: false                   // the hidden title is shown, until the next song
    property bool secret: hideSong == 1 && !answer && title != ""
    property int big: small ? [34, 42, 56][textSize] : [50, 68, 88][textSize]
    property int next: small ? [24, 28, 34][textSize] : [34, 42, 54][textSize]
    property int rest: [30, 36, 36][textSize]
    onTitleChanged: answer = false
    onArtistChanged: answer = false
    onHideSongChanged: answer = false
    onSmallChanged: if (small) settings = false

    Rectangle {
        x: plane.safeX; y: plane.safeY; width: plane.safeWidth; height: plane.safeHeight
        color: "#0b0d12"
        clip: true

        Item {
            id: free
            x: 32; y: plane.freeY - plane.safeY; width: parent.width - 64; height: parent.height - y

            Text { id: name; y: 20; width: parent.width - (plane.small ? 0 : 170); text: !plane.secret ? plane.title : plane.small ? "Guess the song" : "Guess the song. Tap to see it"; color: "white"; font.pixelSize: plane.small ? 26 : 36; elide: Text.ElideRight; maximumLineCount: 1; textFormat: Text.PlainText }
            Text { id: who; anchors.top: name.bottom; width: name.width; text: plane.secret ? "" : plane.artist; color: "#a9afbd"; font.pixelSize: plane.small ? 22 : 28; elide: Text.ElideRight; maximumLineCount: 1; textFormat: Text.PlainText }

            Column {
                anchors.verticalCenter: parent.verticalCenter; anchors.verticalCenterOffset: plane.small ? 34 : 0
                width: parent.width
                spacing: plane.small ? 12 : 36
                visible: plane.message == ""
                Text { width: parent.width; visible: !plane.small && plane.textSize < 2; text: plane.line0; color: "#565c6b"; font.pixelSize: plane.rest; wrapMode: Text.Wrap; maximumLineCount: 2; elide: Text.ElideRight; textFormat: Text.PlainText }
                Text { width: parent.width; text: plane.line1 || "\u266a"; color: "white"; font.pixelSize: plane.big; font.bold: true; wrapMode: Text.Wrap; maximumLineCount: plane.small ? 2 : plane.textSize < 2 ? 4 : 5; elide: Text.ElideRight; textFormat: Text.PlainText }
                Text { width: parent.width; text: plane.line2; color: "#8a90a0"; font.pixelSize: plane.next; wrapMode: Text.Wrap; maximumLineCount: plane.small ? 1 : 2; elide: Text.ElideRight; textFormat: Text.PlainText }
                Text { width: parent.width; visible: !plane.small && plane.textSize < 2; text: plane.line3; color: "#565c6b"; font.pixelSize: plane.rest; wrapMode: Text.Wrap; maximumLineCount: 2; elide: Text.ElideRight; textFormat: Text.PlainText }
            }
            Text { anchors.verticalCenter: parent.verticalCenter; anchors.verticalCenterOffset: plane.small ? 34 : 0; width: parent.width; text: plane.message; color: "#a9afbd"; font.pixelSize: plane.small ? 28 : 40; wrapMode: Text.Wrap; textFormat: Text.PlainText }

            Text { anchors.bottom: parent.bottom; anchors.bottomMargin: 20; text: plane.time; color: "#8fd0ff"; font.pixelSize: plane.small ? 20 : 26 }
            Text { anchors.bottom: parent.bottom; anchors.bottomMargin: 56; visible: !plane.small; width: parent.width - (plane.message == "" ? 256 : 0); wrapMode: Text.Wrap; text: plane.details; color: "#565c6b"; font.pixelSize: 18 }
        }
        Row {
            anchors.right: parent.right; anchors.rightMargin: 24; anchors.bottom: parent.bottom; anchors.bottomMargin: 20
            spacing: 16
            visible: !plane.small && plane.message == ""
            Repeater {
                model: 2
                Rectangle {
                    width: 116; height: 92; radius: 16; color: press.pressed ? "#3a4152" : "#1c212c"
                    Text { anchors.centerIn: parent; text: index ? "+1" : "\u22121"; color: "#c8ccd6"; font.pixelSize: 34 }
                    MouseArea { id: press; anchors.fill: parent; onClicked: index ? plane.forth() : plane.back() }
                }
            }
        }
        MouseArea { x: 0; y: 0; width: parent.width - 200; height: 130; enabled: plane.secret && !plane.small; onClicked: plane.answer = true }
        Rectangle {
            anchors.right: parent.right; anchors.rightMargin: 24; y: 20
            width: 150; height: 76; radius: 16; color: open.pressed ? "#3a4152" : "#1c212c"
            visible: !plane.small
            Text { anchors.centerIn: parent; text: "Settings"; color: "#c8ccd6"; font.pixelSize: 26 }
            MouseArea { id: open; anchors.fill: parent; onClicked: plane.settings = true }
        }
        MouseArea { anchors.fill: parent; enabled: plane.small == 1; onClicked: plane.full() }

        Rectangle {
            anchors.fill: parent; color: "#0b0d12"
            visible: plane.settings && !plane.small
            MouseArea { anchors.fill: parent }    // nothing below it is pressed

            Text { x: 32; y: 34; text: "Settings"; color: "white"; font.pixelSize: 40; font.bold: true }
            Rectangle {
                anchors.right: parent.right; anchors.rightMargin: 24; y: 20
                width: 150; height: 76; radius: 16; color: done.pressed ? "#3a4152" : "#1c212c"
                Text { anchors.centerIn: parent; text: "Done"; color: "#c8ccd6"; font.pixelSize: 26 }
                MouseArea { id: done; anchors.fill: parent; onClicked: plane.settings = false }
            }

            Item {
                x: 32; y: 150; width: parent.width - 64; height: 120
                Text { y: 14; text: "Hide the title and artist"; color: "white"; font.pixelSize: 34 }
                Text { y: 62; text: "Guess the song. Tap where the title is to see it"; color: "#8a90a0"; font.pixelSize: 24 }
                Rectangle {
                    anchors.right: parent.right; y: 24; width: 112; height: 64; radius: 32; color: plane.hideSong ? "#2f7fd0" : "#2a303d"
                    Rectangle { x: plane.hideSong ? 54 : 6; y: 6; width: 52; height: 52; radius: 26; color: "white" }
                }
                MouseArea { anchors.fill: parent; onClicked: plane.hide() }
            }
            Rectangle { x: 32; y: 284; width: parent.width - 64; height: 1; color: "#2a303d" }
            Item {
                x: 32; y: 300; width: parent.width - 64; height: 120
                Text { y: 14; text: "Only while parked"; color: "white"; font.pixelSize: 34 }
                Text { y: 62; text: "No lyrics while the car moves"; color: "#8a90a0"; font.pixelSize: 24 }
                Rectangle {
                    anchors.right: parent.right; y: 24; width: 112; height: 64; radius: 32; color: plane.parkedOnly ? "#2f7fd0" : "#2a303d"
                    Rectangle { x: plane.parkedOnly ? 54 : 6; y: 6; width: 52; height: 52; radius: 26; color: "white" }
                }
                MouseArea { anchors.fill: parent; onClicked: plane.parked() }
            }
            Rectangle { x: 32; y: 434; width: parent.width - 64; height: 1; color: "#2a303d" }
            Item {
                x: 32; y: 450; width: parent.width - 64; height: 120
                Text { y: 14; text: "Size of the lyrics"; color: "white"; font.pixelSize: 34 }
                Text { y: 62; text: ["Small", "Normal", "Big"][plane.textSize]; color: "#8a90a0"; font.pixelSize: 24 }
                Row {
                    anchors.right: parent.right; y: 12; spacing: 16
                    Repeater {
                        model: 2
                        Rectangle {
                            property bool can: index ? plane.textSize < 2 : plane.textSize > 0
                            width: 116; height: 92; radius: 16; color: pick.pressed && can ? "#3a4152" : "#1c212c"
                            Text { anchors.centerIn: parent; text: index ? "A+" : "A\u2212"; color: parent.can ? "#c8ccd6" : "#454b59"; font.pixelSize: index ? 42 : 30 }
                            MouseArea { id: pick; anchors.fill: parent; onClicked: index ? plane.bigger() : plane.smaller() }
                        }
                    }
                }
            }
            Rectangle { x: 32; y: 584; width: parent.width - 64; height: 1; color: "#2a303d" }
            Column {                              // the same sizes, colours and lines as in the full screen
                x: 32; y: 620; width: parent.width - 64; spacing: 36
                Text { visible: plane.textSize < 2; text: "The line before"; color: "#565c6b"; font.pixelSize: plane.rest }
                Text { width: parent.width; text: "The line to sing"; color: "white"; font.pixelSize: plane.big; font.bold: true; wrapMode: Text.Wrap }
                Text { text: "The next line"; color: "#8a90a0"; font.pixelSize: plane.next }
                Text { visible: plane.textSize < 2; text: "And the one after that"; color: "#565c6b"; font.pixelSize: plane.rest }
            }
        }
    }
}
