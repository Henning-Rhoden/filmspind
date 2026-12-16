import QtQuick
import Filmspind

Item {
    id: root

    property string name: ""
    property color color: Theme.textPrimary
    property int size: 16

    implicitWidth: size
    implicitHeight: size

    Image {
        anchors.fill: parent
        source: root.name ? Icons.uri(root.name, root.color.toString()) : ""
        sourceSize: Qt.size(root.size * 2, root.size * 2)
        fillMode: Image.PreserveAspectFit
        smooth: true
        mipmap: true
    }
}
