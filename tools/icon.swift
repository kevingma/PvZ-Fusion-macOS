// icon.swift <file.png>: draws the app's icon, two seeds joining into one.
import AppKit
let side = 1024.0
let image = NSBitmapImageRep(bitmapDataPlanes: nil, pixelsWide: Int(side), pixelsHigh: Int(side), bitsPerSample: 8, samplesPerPixel: 4, hasAlpha: true, isPlanar: false, colorSpaceName: .deviceRGB, bytesPerRow: 0, bitsPerPixel: 0)!
NSGraphicsContext.saveGraphicsState()
NSGraphicsContext.current = NSGraphicsContext(bitmapImageRep: image)
func color(_ hex: Int) -> NSColor { NSColor(deviceRed: Double(hex >> 16) / 255, green: Double(hex >> 8 & 255) / 255, blue: Double(hex & 255) / 255, alpha: 1) }
let tile = NSBezierPath(roundedRect: NSRect(x: 100, y: 100, width: 824, height: 824), xRadius: 186, yRadius: 186)
NSGradient(starting: color(0x2F7D32), ending: color(0x7CC142))!.draw(in: tile, angle: 90)
func seed(_ x: Double, _ turn: Double) -> NSBezierPath {
    let path = NSBezierPath(ovalIn: NSRect(x: -165, y: -230, width: 330, height: 460))
    var move = AffineTransform(translationByX: x, byY: 512)
    move.rotate(byDegrees: turn)
    path.transform(using: move)
    return path
}
let left = seed(412, 24), right = seed(612, -24)
color(0xFFD54A).setFill(); left.fill()
color(0xF28C28).setFill(); right.fill()
NSGraphicsContext.saveGraphicsState()
left.addClip(); color(0xFFF6D6).setFill(); right.fill()
NSGraphicsContext.restoreGraphicsState()
NSGraphicsContext.restoreGraphicsState()
try! image.representation(using: .png, properties: [:])!.write(to: URL(fileURLWithPath: CommandLine.arguments[1]))
