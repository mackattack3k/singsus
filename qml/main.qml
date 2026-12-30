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

    Rectangle {
        x: plane.safeX; y: plane.safeY; width: plane.safeWidth; height: plane.safeHeight
        color: "#0b0d12"
        clip: true

        Item {
            id: free
            x: 32; y: plane.freeY - plane.safeY; width: parent.width - 64; height: parent.height - y

            Text { id: name; y: 20; width: parent.width; text: plane.title; color: "white"; font.pixelSize: plane.small ? 26 : 36; elide: Text.ElideRight; maximumLineCount: 1; textFormat: Text.PlainText }
            Text { id: who; anchors.top: name.bottom; width: parent.width; text: plane.artist; color: "#a9afbd"; font.pixelSize: plane.small ? 22 : 28; elide: Text.ElideRight; maximumLineCount: 1; textFormat: Text.PlainText }

            Column {
                anchors.verticalCenter: parent.verticalCenter; anchors.verticalCenterOffset: plane.small ? 34 : 0
                width: parent.width
                spacing: plane.small ? 12 : 36
                visible: plane.message == ""
                Text { width: parent.width; visible: !plane.small; text: plane.line0; color: "#565c6b"; font.pixelSize: 36; wrapMode: Text.Wrap; maximumLineCount: 2; elide: Text.ElideRight; textFormat: Text.PlainText }
                Text { width: parent.width; text: plane.line1 || "\u266a"; color: "white"; font.pixelSize: plane.small ? 42 : 68; font.bold: true; wrapMode: Text.Wrap; maximumLineCount: plane.small ? 2 : 4; elide: Text.ElideRight; textFormat: Text.PlainText }
                Text { width: parent.width; text: plane.line2; color: "#8a90a0"; font.pixelSize: plane.small ? 28 : 42; wrapMode: Text.Wrap; maximumLineCount: plane.small ? 1 : 2; elide: Text.ElideRight; textFormat: Text.PlainText }
                Text { width: parent.width; visible: !plane.small; text: plane.line3; color: "#565c6b"; font.pixelSize: 36; wrapMode: Text.Wrap; maximumLineCount: 2; elide: Text.ElideRight; textFormat: Text.PlainText }
            }
            Text { anchors.verticalCenter: parent.verticalCenter; anchors.verticalCenterOffset: plane.small ? 34 : 0; width: parent.width; text: plane.message; color: "#a9afbd"; font.pixelSize: plane.small ? 28 : 40; wrapMode: Text.Wrap; textFormat: Text.PlainText }

            Text { anchors.bottom: parent.bottom; anchors.bottomMargin: 20; text: plane.time; color: "#8fd0ff"; font.pixelSize: plane.small ? 20 : 26 }
            Text { anchors.bottom: parent.bottom; anchors.bottomMargin: 56; visible: !plane.small; text: plane.details; color: "#565c6b"; font.pixelSize: 18 }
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
        MouseArea { anchors.fill: parent; enabled: plane.small == 1; onClicked: plane.full() }
    }
}
