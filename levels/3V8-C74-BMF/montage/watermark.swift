// watermark.swift: a transparent 1920 x 1080 PNG with a line of text (large) and more lines (smaller) in a translucent box, for ffmpeg's
// overlay filter (the Homebrew ffmpeg here has no drawtext). Used by montage.py.
//   swift levels/3V8-C74-BMF/montage/watermark.swift <out.png> <x> <y> <line 1> [more lines]
// x, y: the box's top-left corner in pixels (y from the top).
import AppKit

let a = CommandLine.arguments
guard a.count >= 5, let x0 = Double(a[2]), let y0 = Double(a[3]) else {
    FileHandle.standardError.write("usage: watermark.swift <out.png> <x> <y> <line 1> [more lines]\n".data(using: .utf8)!)
    exit(2)
}
let W = 1920, H = 1080
let lines = Array(a[4...])
let rep = NSBitmapImageRep(bitmapDataPlanes: nil, pixelsWide: W, pixelsHigh: H, bitsPerSample: 8, samplesPerPixel: 4,
                           hasAlpha: true, isPlanar: false, colorSpaceName: .deviceRGB, bytesPerRow: 0, bitsPerPixel: 0)!
NSGraphicsContext.saveGraphicsState()
NSGraphicsContext.current = NSGraphicsContext(bitmapImageRep: rep)
NSColor.clear.set()
NSRect(x: 0, y: 0, width: W, height: H).fill()
let big = NSFont.monospacedSystemFont(ofSize: 34, weight: .bold)
let small = NSFont.monospacedSystemFont(ofSize: 23, weight: .medium)
let shadow = NSShadow(); shadow.shadowColor = .black; shadow.shadowOffset = NSSize(width: 2, height: -2); shadow.shadowBlurRadius = 3
let attrs: [[NSAttributedString.Key: Any]] = [
    [.font: big, .foregroundColor: NSColor(calibratedRed: 1, green: 0.93, blue: 0.35, alpha: 1), .shadow: shadow],
    [.font: small, .foregroundColor: NSColor.white, .shadow: shadow]]
let strs = lines.enumerated().map { NSAttributedString(string: $0.element, attributes: attrs[min($0.offset, 1)]) }
let pad = 14.0, gap = 4.0
let w = (strs.map { $0.size().width }.max() ?? 0) + 2 * pad
let h = strs.map { $0.size().height }.reduce(0, +) + gap * Double(strs.count - 1) + 2 * pad
let box = NSRect(x: x0, y: Double(H) - y0 - h, width: w, height: h)
NSColor(calibratedWhite: 0, alpha: 0.55).set()
NSBezierPath(roundedRect: box, xRadius: 10, yRadius: 10).fill()
var y = box.maxY - pad
for s in strs { y -= s.size().height; s.draw(at: NSPoint(x: box.minX + pad, y: y)); y -= gap }
NSGraphicsContext.restoreGraphicsState()
try! rep.representation(using: .png, properties: [:])!.write(to: URL(fileURLWithPath: a[1]))
