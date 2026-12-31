import Foundation
import CoreGraphics
import ImageIO
import UniformTypeIdentifiers
// Makes the pictures that Inks, Cells, On Deck and Squid greet with (shell/Welcome.qml)
// from the developer's, inks.png, cells.png, ondeck.png and squid.png here: the painted
// logo at the top left is covered with the sky around it (a Coons patch from its edges,
// with a little grain), as the logo is drawn over it by Albatross, and the picture is
// written as a JPEG. Needs a Mac.
//
//     swiftc -O design/welcome/make.swift -o /tmp/welcome
//     /tmp/welcome design/welcome/inks.png shell/images/welcome/inks.jpg 0.78
//     /tmp/welcome design/welcome/cells.png shell/images/welcome/cells.jpg 0.78
//     /tmp/welcome design/welcome/ondeck.png shell/images/welcome/ondeck.jpg 0.78 58 26 372 110 70
//     /tmp/welcome design/welcome/squid.png shell/images/welcome/squid.jpg 0.78
//
// The four numbers after the quality are another place for the logo (left, top,
// right, bottom); a fifth leaves out the patch's left edge, for a picture with
// something there such as On Deck's ropes, and takes the top and bottom edges from
// no further left than it.
//
// The pictures for About (inks-about.jpg, cells-about.jpg) are the middle of the same
// pictures, 952 by 560 pixels from (360, 92), without the buttons, at quality 0.8.
// On Deck's and Squid's (ondeck-about.jpg, squid-about.jpg) are wider, 1332 by 560 from
// (170, 92), with the albatross and the tentacle.
let a = CommandLine.arguments
let src = CGImageSourceCreateWithURL(URL(fileURLWithPath: a[1]) as CFURL, nil)!
let img = CGImageSourceCreateImageAtIndex(src, 0, nil)!
let w = img.width, h = img.height
var px = [UInt8](repeating: 0, count: w * h * 4)
let cs = CGColorSpaceCreateDeviceRGB()
let ctx = CGContext(data: &px, width: w, height: h, bitsPerComponent: 8, bytesPerRow: w * 4,
                    space: cs, bitmapInfo: CGImageAlphaInfo.noneSkipLast.rawValue)!
ctx.draw(img, in: CGRect(x: 0, y: 0, width: w, height: h))
// The memory is top row first.
let place = a.count >= 8 ? (4...7).map { Int(a[$0])! } : [40, 30, 380, 128]
let x0 = place[0], y0 = place[1], x1 = place[2], y1 = place[3]
// Without the left edge: the top and bottom are taken from no further left than this.
let noLeft = a.count >= 9 ? Int(a[8])! : -1
func p(_ x: Int, _ y: Int, _ c: Int) -> Double { Double(px[(y * w + x) * 4 + c]) }
// Edges averaged over a few pixels, so that a stray pixel does not streak.
func edge(_ x: Int, _ y: Int, _ c: Int) -> Double {
    var s = 0.0, n = 0.0
    for dy in -2...2 { for dx in -2...2 {
        let xx = min(w - 1, max(0, x + dx)), yy = min(h - 1, max(0, y + dy))
        s += p(xx, yy, c); n += 1 } }
    return s / n
}
var out = px
srand48(7)
for y in y0...y1 {
    for x in x0...x1 {
        let u = Double(x - x0) / Double(x1 - x0), v = Double(y - y0) / Double(y1 - y0)
        let grain = (drand48() - 0.5) * 2.0
        for c in 0..<3 {
            let top = edge(x, y0, c), bottom = edge(x, y1, c)
            let left = edge(x0, y, c), right = edge(x1, y, c)
            let c00 = edge(x0, y0, c), c10 = edge(x1, y0, c), c01 = edge(x0, y1, c), c11 = edge(x1, y1, c)
            var value = (1 - v) * top + v * bottom + (1 - u) * left + u * right
                - ((1 - u) * (1 - v) * c00 + u * (1 - v) * c10 + (1 - u) * v * c01 + u * v * c11)
            if noLeft >= 0 {
                // The right edge, bent by how the top and bottom change towards the left.
                let near = max(x, noLeft)
                value = right + (1 - v) * (edge(near, y0, c) - c10) + v * (edge(near, y1, c) - c11)
            }
            out[(y * w + x) * 4 + c] = UInt8(max(0, min(255, value + grain)))
        }
    }
}
let outCtx = CGContext(data: &out, width: w, height: h, bitsPerComponent: 8, bytesPerRow: w * 4,
                       space: cs, bitmapInfo: CGImageAlphaInfo.noneSkipLast.rawValue)!
let result = outCtx.makeImage()!
let dst = CGImageDestinationCreateWithURL(URL(fileURLWithPath: a[2]) as CFURL, UTType.jpeg.identifier as CFString, 1, nil)!
CGImageDestinationAddImage(dst, result, [kCGImageDestinationLossyCompressionQuality: Double(a[3])!] as CFDictionary)
CGImageDestinationFinalize(dst)
