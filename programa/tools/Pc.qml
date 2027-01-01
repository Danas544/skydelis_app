// The PC window: the unit's screen on the left, the driver display on the right. Only tools/preview.py uses it.
import QtQuick 2.0
Rectangle {
    id: pc
    width: 1480; height: 800; color: "#3d4a55"
    property real k: Math.min(height / 1024, width / 1900)
    property int shot: 0
    property alias unit: unit.item
    Item { width: 768 * pc.k; height: 1024 * pc.k; clip: true
        Loader { id: unit; source: "../qml/main.qml"; width: 768; height: 1024; scale: pc.k; transformOrigin: Item.TopLeft } }
    Item {
        x: 768 * pc.k + 20; width: pc.width - x - 20; height: pc.height
        Rectangle {
            id: dim
            property real s: width / 1120
            width: parent.width; height: 480 * s; anchors.verticalCenter: parent.verticalCenter; radius: 30 * s; color: "#05080a"; clip: true
            Image { anchors.horizontalCenter: parent.horizontalCenter; width: 640 * dim.s; height: 480 * dim.s; cache: false; source: "image://dim/" + pc.shot }
            Repeater { model: [["0", "km/h", 170], ["", "galia", 950]]
                Rectangle { x: (modelData[2] - 150) * dim.s; y: 90 * dim.s; width: 300 * dim.s; height: width; radius: width / 2; color: "#0a1014"; border.width: 8 * dim.s; border.color: "#33424c"
                    Text { anchors.centerIn: parent; text: modelData[0]; color: "white"; font.pixelSize: Math.max(8, 92 * dim.s) }
                    Text { anchors.horizontalCenter: parent.horizontalCenter; y: parent.height * 0.7; text: modelData[1]; color: "#8a99a4"; font.pixelSize: Math.max(8, 26 * dim.s) } } }
        }
        Text { anchors.top: dim.bottom; anchors.topMargin: 14; width: parent.width; wrapMode: Text.WordWrap; color: "#dfe7ec"; font.pixelSize: 17
            text: "Taip atrodytų prietaisų skydelis. Ratai nupiešti apytiksliai, skaičiai pavyzdiniai, laikas tikras.\nH: pusė ekrano arba visas.   V: lyg automobilis važiuotų." }
    }
}
