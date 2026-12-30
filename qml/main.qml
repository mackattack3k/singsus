// The first version only shows what the unit knows about the song. src/shell.cpp sets the properties.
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
    property string watch: ""
    property string title: ""
    property string artist: ""
    property string album: ""
    property string genre: ""
    property string composer: ""
    property string app: ""
    property string time: ""
    property string details: ""
    signal full()

    Rectangle {
        x: plane.safeX; y: plane.safeY; width: plane.safeWidth; height: plane.safeHeight
        color: "#0b0d12"
        clip: true

        Column {
            x: 32; y: plane.freeY - plane.safeY + 24; width: parent.width - 64
            spacing: plane.small ? 6 : 16

            Text { width: parent.width; text: plane.title || "No song yet"; color: "white"; font.pixelSize: plane.small ? 34 : 48; wrapMode: Text.Wrap; maximumLineCount: 3; elide: Text.ElideRight; textFormat: Text.PlainText }
            Text { width: parent.width; text: plane.artist; color: "#c8ccd6"; font.pixelSize: plane.small ? 26 : 34; elide: Text.ElideRight; textFormat: Text.PlainText }
            Text { text: plane.time; color: "#8fd0ff"; font.pixelSize: plane.small ? 40 : 72 }
            Text { width: parent.width; visible: !plane.small; text: plane.details; color: "#8a90a0"; font.pixelSize: 22; wrapMode: Text.Wrap }
            Text { width: parent.width; visible: !plane.small; text: "Album: " + plane.album + "\nGenre: " + plane.genre + "\nComposer: " + plane.composer + "\nApp: " + plane.app; color: "#8a90a0"; font.pixelSize: 22; wrapMode: Text.Wrap; textFormat: Text.PlainText }
            Text { width: parent.width; text: plane.watch; color: "#8a90a0"; font.pixelSize: 20; wrapMode: Text.Wrap }
        }
        MouseArea { anchors.fill: parent; enabled: plane.small == 1; onClicked: plane.full() }
    }
}
