pragma Singleton
import QtQuick

// NevaraTube design system: tokens for day/night, metrics and motion.
QtObject {
    id: root

    // --- mode -------------------------------------------------------------
    property int mode: 0              // 0 auto, 1 day, 2 night (bound in Main.qml)
    property bool systemDark: false   // bound in Main.qml from the system palette
    readonly property bool dark: mode === 2 || (mode === 0 && systemDark)
    readonly property bool touch: Qt.platform.os === "android" || Qt.platform.os === "ios"

    // --- colour tokens (every one animates when the theme flips) ----------
    property color bg:            dark ? "#090B12" : "#F3F4FA"
    property color bgAlt:         dark ? "#0E1119" : "#EBEDF6"
    property color surface:       dark ? "#141824" : "#FFFFFF"
    property color surfaceHi:     dark ? "#1C2233" : "#F0F2FA"
    property color outline:       dark ? "#262D44" : "#E1E4F0"
    property color text:          dark ? "#F3F5FC" : "#11131C"
    property color textDim:       dark ? "#A3ABC4" : "#575E75"
    property color textFaint:     dark ? "#6C7491" : "#9097AE"
    property color primary:       dark ? "#8F7DFF" : "#6C4DFF"
    property color accent:        dark ? "#2DD4F0" : "#00B4E6"
    property color primaryText:     "#FFFFFF"
    property color success:       dark ? "#34D399" : "#10B981"
    property color warning:       dark ? "#FBBF24" : "#F59E0B"
    property color danger:        dark ? "#FB7185" : "#F43F5E"
    property color scrim:         dark ? "#B3000000" : "#8C0E1020"
    property color shadow:        dark ? "#66000000" : "#1A1E2A5A"

    Behavior on bg        { ColorAnimation { duration: root.slow; easing.type: Easing.InOutQuad } }
    Behavior on bgAlt     { ColorAnimation { duration: root.slow; easing.type: Easing.InOutQuad } }
    Behavior on surface   { ColorAnimation { duration: root.slow; easing.type: Easing.InOutQuad } }
    Behavior on surfaceHi { ColorAnimation { duration: root.slow; easing.type: Easing.InOutQuad } }
    Behavior on outline   { ColorAnimation { duration: root.slow; easing.type: Easing.InOutQuad } }
    Behavior on text      { ColorAnimation { duration: root.slow; easing.type: Easing.InOutQuad } }
    Behavior on textDim   { ColorAnimation { duration: root.slow; easing.type: Easing.InOutQuad } }
    Behavior on textFaint { ColorAnimation { duration: root.slow; easing.type: Easing.InOutQuad } }
    Behavior on primary   { ColorAnimation { duration: root.slow; easing.type: Easing.InOutQuad } }
    Behavior on accent    { ColorAnimation { duration: root.slow; easing.type: Easing.InOutQuad } }
    Behavior on success   { ColorAnimation { duration: root.slow; easing.type: Easing.InOutQuad } }
    Behavior on warning   { ColorAnimation { duration: root.slow; easing.type: Easing.InOutQuad } }
    Behavior on danger    { ColorAnimation { duration: root.slow; easing.type: Easing.InOutQuad } }

    // tinted backgrounds derived from the animated colours
    readonly property color primarySoft: Qt.rgba(primary.r, primary.g, primary.b, dark ? 0.20 : 0.12)
    readonly property color successSoft: Qt.rgba(success.r, success.g, success.b, dark ? 0.18 : 0.12)
    readonly property color warningSoft: Qt.rgba(warning.r, warning.g, warning.b, dark ? 0.18 : 0.14)
    readonly property color dangerSoft:  Qt.rgba(danger.r, danger.g, danger.b, dark ? 0.18 : 0.12)

    // --- metrics (touch devices get larger targets) -----------------------
    readonly property int hit:         touch ? 52 : 40
    readonly property int hitLarge:    touch ? 60 : 48
    readonly property int radius:      touch ? 24 : 20
    readonly property int radiusSmall: 14
    readonly property int pad:         touch ? 20 : 16
    readonly property int gap:         touch ? 14 : 12
    readonly property int fontSmall:   touch ? 13 : 12
    readonly property int fontBody:    touch ? 16 : 14
    readonly property int fontLead:    touch ? 18 : 16
    readonly property int fontTitle:   touch ? 26 : 24
    readonly property int fontHero:    touch ? 32 : 36

    // --- motion -----------------------------------------------------------
    readonly property int fast: 140
    readonly property int base: 260
    readonly property int slow: 420
    readonly property int easeOut: Easing.OutCubic
}
