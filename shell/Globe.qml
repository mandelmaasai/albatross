import QtQuick

// The internet in the firewall's picture: a blue globe of our own, the land as dots and a few
// white lines across it, as of the network. It turns slowly while turning is set, and is
// drawn once otherwise.
Canvas {
    id: globe

    property bool turning: false
    // How far it has turned, in degrees of longitude.
    property real turn: 20

    // The land, coarsely: for each latitude, the longitudes from and to that are land, drawn
    // from memory, not from a map.
    readonly property var land: ({
        "80": [[-100, -70], [-60, -20], [15, 25], [55, 65], [95, 105]],
        "70": [[-165, -145], [-130, -70], [-55, -25], [15, 30], [40, 180]],
        "60": [[-165, -140], [-135, -65], [-50, -40], [5, 30], [30, 170]],
        "50": [[-125, -60], [-5, -5], [-5, 40], [40, 140], [155, 160]],
        "40": [[-125, -75], [-10, 0], [10, 45], [50, 120], [125, 140]],
        "30": [[-115, -80], [-10, 30], [35, 60], [60, 120], [130, 130]],
        "20": [[-105, -90], [-80, -75], [-15, 35], [40, 55], [70, 85], [95, 110]],
        "10": [[-85, -75], [-75, -60], [-15, 40], [45, 50], [75, 80], [100, 105], [120, 125]],
        "0": [[-80, -50], [10, 40], [100, 100], [110, 115], [120, 140]],
        "-10": [[-75, -35], [15, 40], [110, 120], [130, 150]],
        "-20": [[-70, -40], [15, 35], [45, 45], [115, 150]],
        "-30": [[-70, -50], [20, 30], [115, 150]],
        "-40": [[-73, -63], [145, 145], [175, 175]],
        "-50": [[-72, -68]],
        "-70": [[-180, 180]],
        "-80": [[-180, 180]]
    })
    // The dots, every 6 degrees, each as [latitude, longitude], made once.
    readonly property var dots: {
        const found = []
        for (let lat = -84; lat <= 84; lat += 6) {
            const row = land[String(Math.round(lat / 10) * 10)] ?? []
            for (let lon = -177; lon < 180; lon += 6) {
                if (row.some(range => lon >= range[0] - 3 && lon <= range[1] + 3))
                    found.push([lat, lon])
            }
        }
        return found
    }
    // The network's lines: great circles, each as the latitude and longitude of its pole.
    readonly property var lines: [[62, 10], [-40, 70], [25, -100], [-70, -20]]

    implicitWidth: 120
    implicitHeight: 120

    // About 30 times a second, a turn in 40 seconds, and on from where it stopped.
    Timer {
        running: globe.turning && globe.visible
        interval: 33
        repeat: true
        onTriggered: globe.turn = (globe.turn + 0.3) % 360
    }
    onTurnChanged: requestPaint()
    onWidthChanged: requestPaint()

    onPaint: {
        const c = getContext("2d")
        c.reset()
        const r = Math.min(width, height) / 2 - 1
        const mx = width / 2
        const my = height / 2
        const rad = Math.PI / 180
        // Tilted, so that more of the north is seen.
        const tilt = 18 * rad
        const project = (lat, lon) => {
            const p = lat * rad
            const l = (lon - globe.turn) * rad
            const x = Math.cos(p) * Math.sin(l)
            const y = Math.cos(tilt) * Math.sin(p) - Math.sin(tilt) * Math.cos(p) * Math.cos(l)
            const z = Math.sin(tilt) * Math.sin(p) + Math.cos(tilt) * Math.cos(p) * Math.cos(l)
            return [mx + x * r, my - y * r, z]
        }

        // The sea: light at the top left, deeper at the edge.
        const sea = c.createRadialGradient(mx - r * 0.35, my - r * 0.4, r * 0.1, mx, my, r)
        sea.addColorStop(0, "#e6f7fd")
        sea.addColorStop(0.55, "#8fd3f1")
        sea.addColorStop(1, "#3aa6db")
        c.fillStyle = sea
        c.beginPath()
        c.arc(mx, my, r, 0, 2 * Math.PI)
        c.fill()

        // The land, smaller and paler towards the edge.
        for (const dot of globe.dots) {
            const [x, y, z] = project(dot[0], dot[1])
            if (z <= 0.05)
                continue
            c.globalAlpha = 0.35 + 0.65 * z
            c.fillStyle = dot[0] > 45 || dot[0] < -60 ? "#2b4fa8" : "#1d3d8f"
            c.beginPath()
            c.arc(x, y, 0.6 + 1.6 * z, 0, 2 * Math.PI)
            c.fill()
        }
        c.globalAlpha = 1

        // The network: the side of each line that faces us.
        c.strokeStyle = "rgba(255, 255, 255, 0.9)"
        c.lineWidth = 1.4
        for (const pole of globe.lines) {
            const p = pole[0] * rad
            const l = pole[1] * rad
            // Two directions at right angles to the pole, which the circle goes round.
            const n = [Math.cos(p) * Math.cos(l), Math.cos(p) * Math.sin(l), Math.sin(p)]
            const a = Math.abs(n[2]) < 0.9 ? [0, 0, 1] : [1, 0, 0]
            let u = [n[1] * a[2] - n[2] * a[1], n[2] * a[0] - n[0] * a[2], n[0] * a[1] - n[1] * a[0]]
            const length = Math.hypot(u[0], u[1], u[2])
            u = u.map(v => v / length)
            const v = [n[1] * u[2] - n[2] * u[1], n[2] * u[0] - n[0] * u[2], n[0] * u[1] - n[1] * u[0]]
            let drawing = false
            c.beginPath()
            for (let step = 0; step <= 96; ++step) {
                const t = step / 96 * 2 * Math.PI
                const q = [u[0] * Math.cos(t) + v[0] * Math.sin(t), u[1] * Math.cos(t) + v[1] * Math.sin(t),
                           u[2] * Math.cos(t) + v[2] * Math.sin(t)]
                const [x, y, z] = project(Math.asin(q[2]) / rad, Math.atan2(q[1], q[0]) / rad)
                if (z > 0) {
                    if (drawing)
                        c.lineTo(x, y)
                    else
                        c.moveTo(x, y)
                    drawing = true
                } else {
                    drawing = false
                }
            }
            c.stroke()
        }

        // A shine at the top left, and a thin edge.
        const shine = c.createRadialGradient(mx - r * 0.4, my - r * 0.45, 0, mx - r * 0.4, my - r * 0.45, r * 0.6)
        shine.addColorStop(0, "rgba(255, 255, 255, 0.55)")
        shine.addColorStop(1, "rgba(255, 255, 255, 0)")
        c.fillStyle = shine
        c.beginPath()
        c.arc(mx, my, r, 0, 2 * Math.PI)
        c.fill()
        c.strokeStyle = "#2f8fc4"
        c.lineWidth = 1.5
        c.stroke()
    }
}
