// The whole screen of the unit, see-through, with the app inside the place it was given.
// src/shell.cpp sets the properties below. Never write those numbers into the QML.
import QtQuick 2.0

Item {
    id: plane
    width: 768; height: 1024

    property int safeX: 0
    property int safeY: 0
    property int safeWidth: 0
    property int safeHeight: 0
    property int freeY: 0                         // where the part below the unit's own banner begins
    property int layoutState: 0                   // 3: a place on the home screen, 4: full screen
    property int now: 0                           // what is on the driver display, 0: the car's own map
    property int drives: 0
    property int tone: 0
    property string note: ""
    signal fullScreenAsked()
    signal asked(int what)                        // 1 to 4: a look; 10 to 14: the colours

    property variant tones: [["Šiaurė", "#8cf0dc"], ["Gintaras", "#ffc46a"], ["Miškas", "#c9eba6"], ["Raudona", "#ff7a62"], ["Naktis", "#c4d4f0"]]      // as in src/draw.c
    property bool full: layoutState === 4

    // the program's own words for what went wrong (src/display.c), for people
    function said(n) {
        if (n.indexOf("Another app") === 0) return "Vietą užėmė kita programa. Uždaryk Android Auto+ žemėlapį ir bandyk dar kartą."
        if (n.indexOf("The car does not tell") === 0) return "Automobilis nepraneša, ar jis stovi, todėl vaizdas nerodomas."
        if (n.indexOf("The car took") === 0) return "Automobilis grąžino savo vaizdą. Bandyk dar kartą."
        if (n.indexOf("Only the 12.3") === 0) return "Tinka tik 12,3 colio prietaisų skydeliui."
        if (n.indexOf("Restart the unit") === 0) return "Pirma perkrauk ekraną: ankstesnio vaizdo nepavyko nuimti."
        return "Nepavyko. Priežastis įrašyta programos žurnale."
    }

    Rectangle {                                   // everything outside of the app's place stays see-through
        x: plane.safeX; y: plane.safeY; width: plane.safeWidth; height: plane.safeHeight
        color: "#0e161c"
    }
    Item {                                        // nothing to press above freeY: the unit takes the touches there
        x: plane.safeX + 24; width: plane.safeWidth - 48
        y: plane.freeY + 12; height: plane.safeY + plane.safeHeight - plane.freeY - 24

        Text {
            objectName: "note"
            width: parent.width - (wide.visible ? 190 : 0); height: 64; verticalAlignment: Text.AlignVCenter
            wrapMode: Text.WordWrap; maximumLineCount: 2; textFormat: Text.PlainText; font.pixelSize: 24
            color: plane.note !== "" && !plane.now && !plane.drives ? "#f3c25b" : "#f3f6f7"
            text: plane.drives ? "Važiuojant rodomas automobilio vaizdas. Sustojęs galėsi vėl pasirinkti." : plane.now ? "Rodoma už vairo. Paliesk dar kartą, kad nuimtum."
                : plane.note !== "" ? plane.said(plane.note) : "Pasirink, ką rodyti už vairo."
        }
        Btn { id: wide; objectName: "full screen"; anchors.right: parent.right; visible: !plane.full; width: 176; height: 64; label: "Visas ekranas"; onClicked: plane.fullScreenAsked() }

        Grid {
            id: tiles
            y: 80; width: parent.width; spacing: 14
            columns: plane.full ? 2 : 4
            Repeater {
                model: [["clock", "Laikrodis"], ["use", "Sąnaudos"], ["fuel", "Kuras"], ["care", "Priežiūra"]]
                Rectangle {
                    objectName: modelData[0]
                    property bool on: plane.now === index + 1
                    width: (tiles.width - (tiles.columns - 1) * tiles.spacing) / tiles.columns; height: pic.height + (plane.full ? 62 : 54)
                    radius: 14; color: on ? plane.tones[plane.tone][1] : touch.pressed ? "#3a5165" : "#243340"; opacity: plane.drives ? 0.4 : 1
                    Image {
                        id: pic
                        x: 6; y: 6; width: parent.width - 12; height: width * 364 / 480; smooth: true
                        source: "pictures/" + modelData[0] + plane.tone + ".png"
                    }
                    Text { anchors.top: pic.bottom; anchors.bottom: parent.bottom; width: parent.width; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter
                        text: modelData[1]; color: parent.on ? "#0d1820" : "#f3f6f7"; font.pixelSize: plane.full ? 27 : 24; font.bold: true }
                    MouseArea { id: touch; anchors.fill: parent; enabled: !plane.drives; onClicked: plane.asked(index + 1) }
                }
            }
        }
        Row {
            id: colours
            anchors.top: tiles.bottom; anchors.topMargin: 16; spacing: 14
            Repeater {
                model: plane.tones
                Rectangle {
                    objectName: "tone" + index
                    width: (tiles.width - 4 * 14) / 5; height: plane.full ? 84 : 76; radius: 8
                    color: plane.tone === index ? modelData[1] : "#243340"
                    Image { x: 4; y: 4; width: parent.width - 8; height: parent.height - 8; source: "pictures/tone" + index + ".png"; smooth: true }
                    Rectangle { x: 4; width: parent.width - 8; height: 30; anchors.bottom: parent.bottom; anchors.bottomMargin: 4; color: "#a0000000"
                        Text { anchors.centerIn: parent; text: modelData[0]; color: "#ffffff"; font.pixelSize: 21; font.bold: plane.tone === index } }
                    MouseArea { anchors.fill: parent; onClicked: plane.asked(10 + index) }
                }
            }
        }
    }
}
