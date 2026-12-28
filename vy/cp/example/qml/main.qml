// CarPlay Example - the least that a page needs: CarPlay wherever the app is, how things stand while there is none, and a way to full view.
//
// The window covers all 768 x 1024 pixels, see-through. shell.cpp sets the properties below, and the core draws the picture over this page.
import QtQuick 2.0

Item {
    id: plane
    width: 768; height: 1024

    property int safeX: 0                         // the app's place on the screen
    property int safeY: 0
    property int safeWidth: 0
    property int safeHeight: 0
    property int freeY: 0                         // on the home screen the unit takes the touches above this
    property int layoutState: 0                   // 2: closed on the home screen, 3: open there, 4: full view
    property int car: 0                           // carplay_link in core/carplay_core.h
    property int sum: 0                           // carplay_sum, with car -2: the number of a CarPlay program that is not known
    property int size: 0                          // carplay_size
    property int live: 0                          // carplay_live
    property int pictureHeight: 0                 // of the iPhone's picture while it is on the screen
    property int dim: 0                           // dim_state: the iPhone's map on the driver display
    property int dimRate: 0                       // pictures a second it was switched on with
    property int under: 0                         // carplay_plane. 1: an IHU 3.0, where the picture lies under this page and only in full view
    property int refused: 0                       // 1: the car was asked to take this app off, and has not done it
    property bool sure: false                     // the question before that is open
    signal fullScreenAsked()
    signal command(int what, int value)           // 1: carplay_resize, 2: carplay_show(value), 3: carplay_press, 4: dim_map(value), 5: dim_way(value), 6: take this app off the car
    property bool shown: layoutState === 3 || layoutState === 4
    property bool showing: shown && live === 2 && (full || !under)
    property bool full: layoutState === 4

    onFullChanged: sure = false
    onShowingChanged: sure = false
    onShownChanged: command(2, shown ? 1 : 0)
    onCarChanged: if (car === 2 && shown) command(2, 1)      // after an iPhone was unplugged

    Rectangle {
        id: box
        objectName: "box"
        visible: plane.safeWidth > 0
        x: plane.safeX; y: plane.safeY; width: plane.safeWidth; height: plane.safeHeight
        color: plane.showing && plane.under ? "transparent" : "#131315"
        Text {
            objectName: "says"
            visible: !plane.showing
            anchors.centerIn: parent; anchors.verticalCenterOffset: (plane.freeY - plane.safeY) / 2
            width: parent.width - 72; horizontalAlignment: Text.AlignHCenter; wrapMode: Text.WordWrap
            color: "#ffffff"; font.pixelSize: 32
            text: plane.car === -3 ? "Another CarPlay app is running. Only one can." : plane.car === -2 ? "This car has another CarPlay program: " + (plane.sum >>> 0).toString(16).toUpperCase() + ". Nothing was changed."
                : plane.car === -1 ? "The car's CarPlay program is out of reach." : plane.car === 0 ? "Looking for the car's CarPlay program." : plane.car === 1 ? "Connect the iPhone."
                : plane.live < 0 ? "CarPlay did not come (" + plane.live + "). " + (plane.full ? "Tap to try again." : "Tap for full view.") : plane.live === 1 ? "Opening CarPlay." : plane.full ? "Tap to open CarPlay." : "Tap for full view."
        }
        MouseArea {
            objectName: "touch"
            anchors.fill: parent
            onPressed: if (plane.showing && plane.full) plane.command(3, 1)
            onClicked: if (!plane.full) plane.fullScreenAsked(); else if (plane.car === 2 && plane.live < 1) { if (plane.size === 0) plane.command(1, 1); plane.command(2, 1) }
        }
        Rectangle {                               // the map on the driver display: to be set while the iPhone's picture is not there
            objectName: "map"
            visible: plane.full && !plane.showing
            anchors.horizontalCenter: parent.horizontalCenter; anchors.bottom: parent.bottom; anchors.bottomMargin: 36
            width: parent.width - 72; height: 120; radius: 14
            color: mapTouch.pressed ? "#284558" : "#1d2c38"
            Text {
                objectName: "mapSays"
                anchors.centerIn: parent; width: parent.width - 32; horizontalAlignment: Text.AlignHCenter; wrapMode: Text.WordWrap
                color: "#ffffff"; font.pixelSize: 24
                text: "Map on the driver display: " + (plane.dim === 0 ? "off" : plane.dim === 1 ? "on, waiting for the iPhone" : plane.dim === 2 ? "unplug the iPhone and connect it again"
                    : plane.dim === 3 ? "asked for" : plane.dim === 4 ? "this iPhone sends none" : plane.dim === 5 ? "live" : plane.dim === -1 ? "switched off, it did not work. Tap to try again"
                    : plane.dim === -3 ? "not possible with this car's software" : plane.dim === -5 ? "too slow, until the iPhone connects again" : "failed (" + plane.dim + ")")
            }
            MouseArea { id: mapTouch; anchors.fill: parent; onClicked: plane.command(4, plane.dim === 0 || plane.dim === -1 ? 30 : 0) }
        }
        Rectangle {
            objectName: "remove"
            visible: plane.full && !plane.showing
            anchors.right: parent.right; anchors.rightMargin: 36; anchors.top: parent.top; anchors.topMargin: 36
            width: plane.refused ? 460 : 200; height: 76; radius: 14
            color: removeTouch.pressed ? "#5a2b2b" : "#2a2a2e"
            Text { anchors.centerIn: parent; text: plane.refused ? "Not uninstalled last time. Try again" : "Uninstall"; color: "#ffffff"; font.pixelSize: 24 }
            MouseArea { id: removeTouch; anchors.fill: parent; onClicked: plane.sure = true }
        }
        Rectangle {                               // the question, over all of it
            objectName: "question"
            visible: plane.sure
            anchors.fill: parent; color: "#131315"
            MouseArea { anchors.fill: parent }    // nothing leaks through to the page behind
            Text {
                anchors.centerIn: parent; anchors.verticalCenterOffset: -120
                width: parent.width - 72; horizontalAlignment: Text.AlignHCenter; wrapMode: Text.WordWrap
                color: "#ffffff"; font.pixelSize: 30
                text: "Uninstall VY-CarPlay and its settings? The app closes. The car's own CarPlay and VY-AA stay."
            }
            Rectangle {
                objectName: "keep"
                x: 36; anchors.bottom: parent.bottom; anchors.bottomMargin: 220; width: (parent.width - 108) / 2; height: 100; radius: 14
                color: keepTouch.pressed ? "#284558" : "#1d2c38"
                Text { anchors.centerIn: parent; text: "Keep"; color: "#ffffff"; font.pixelSize: 28 }
                MouseArea { id: keepTouch; anchors.fill: parent; onClicked: plane.sure = false }
            }
            Rectangle {
                objectName: "off"
                anchors.right: parent.right; anchors.rightMargin: 36; anchors.bottom: parent.bottom; anchors.bottomMargin: 220; width: (parent.width - 108) / 2; height: 100; radius: 14
                color: offTouch.pressed ? "#a04040" : "#7a2f2f"
                Text { anchors.centerIn: parent; text: "Uninstall"; color: "#ffffff"; font.pixelSize: 28 }
                MouseArea { id: offTouch; anchors.fill: parent; onClicked: { plane.sure = false; plane.command(6, 1) } }
            }
        }
    }
}
