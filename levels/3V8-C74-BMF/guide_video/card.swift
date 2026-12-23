// card.swift: one transparent 1920 x 1080 overlay PNG for the guide video of 3V8-C74-BMF, from a JSON spec.
// The Homebrew ffmpeg here has no drawtext, so make_guide_video.py draws every caption state with this and lays the
// PNGs over the recording.
//   swiftc -O card.swift -o card;  card <spec.json> <out.png>
// Spec: {"boxes": [Box], "panel": Panel}; pixels, y from the top.
//   Box: {"x", "y", "align": "left" | "center" | "right" (x is that edge or the centre), "width" (optional, fixed),
//         "lines": [...]}. A line starting with "#" is large and yellow, "~" large and white, "-" small and grey;
//         any other line is small and white.
//   Panel: the two rows of 19 ?-blocks, {"y" (top) or "bottom", "title", "note", "rows": [{"label", "sub", "chosen": [block numbers
//         1-19], "done": [...], "active": bool}]}. Chosen blocks are yellow, done ones green, the rest grey; an
//         inactive row is dimmed.
import AppKit

struct Box: Decodable { let x: Double; let y: Double; let align: String?; let width: Double?; let lines: [String] }
struct Row: Decodable { let label: String; let sub: String?; let chosen: [Int]; let done: [Int]; let active: Bool }
struct Panel: Decodable { let y: Double?; let bottom: Double?; let title: String?; let note: String?; let rows: [Row] }
struct Spec: Decodable { let boxes: [Box]?; let panel: Panel? }

let args = CommandLine.arguments
guard args.count == 3 else {
    FileHandle.standardError.write("usage: card <spec.json> <out.png>\n".data(using: .utf8)!); exit(2)
}
let spec = try! JSONDecoder().decode(Spec.self, from: Data(contentsOf: URL(fileURLWithPath: args[1])))
let W = 1920.0, H = 1080.0
let rep = NSBitmapImageRep(bitmapDataPlanes: nil, pixelsWide: Int(W), pixelsHigh: Int(H), bitsPerSample: 8,
                           samplesPerPixel: 4, hasAlpha: true, isPlanar: false, colorSpaceName: .deviceRGB,
                           bytesPerRow: 0, bitsPerPixel: 0)!
NSGraphicsContext.saveGraphicsState()
NSGraphicsContext.current = NSGraphicsContext(bitmapImageRep: rep)
NSColor.clear.set()
NSRect(x: 0, y: 0, width: W, height: H).fill()

func rect(_ x: Double, _ top: Double, _ w: Double, _ h: Double) -> NSRect { NSRect(x: x, y: H - top - h, width: w, height: h) }
let shadow = NSShadow()
shadow.shadowColor = NSColor.black.withAlphaComponent(0.9); shadow.shadowOffset = NSSize(width: 2, height: -2)
shadow.shadowBlurRadius = 3
let yellow = NSColor(calibratedRed: 1, green: 0.87, blue: 0.28, alpha: 1)
let green = NSColor(calibratedRed: 0.36, green: 0.86, blue: 0.42, alpha: 1)
func text(_ s: String, _ size: Double, _ color: NSColor, _ weight: NSFont.Weight, shadowed: Bool = true) -> NSAttributedString {
    var a: [NSAttributedString.Key: Any] = [.font: NSFont.systemFont(ofSize: size, weight: weight), .foregroundColor: color]
    if shadowed { a[.shadow] = shadow }
    return NSAttributedString(string: s, attributes: a)
}
func styled(_ line: String) -> NSAttributedString {
    if line.hasPrefix("#") { return text(String(line.dropFirst()), 42, yellow, .bold) }
    if line.hasPrefix("~") { return text(String(line.dropFirst()), 42, .white, .bold) }
    if line.hasPrefix("-") { return text(String(line.dropFirst()), 26, NSColor(white: 0.75, alpha: 1), .medium) }
    return text(line, 29, .white, .semibold)
}
func backing(_ r: NSRect) {
    let path = NSBezierPath(roundedRect: r, xRadius: 14, yRadius: 14)
    NSColor(calibratedWhite: 0.04, alpha: 0.80).set(); path.fill()
    NSColor(calibratedWhite: 1, alpha: 0.35).set(); path.lineWidth = 2; path.stroke()
}

for b in spec.boxes ?? [] {
    let strs = b.lines.map(styled)
    let pad = 18.0, gap = 5.0
    let w = b.width ?? ((strs.map { $0.size().width }.max() ?? 0) + 2 * pad)
    let h = strs.map { $0.size().height }.reduce(0, +) + gap * Double(max(strs.count - 1, 0)) + 2 * pad
    let x0 = b.align == "center" ? b.x - w / 2 : b.align == "right" ? b.x - w : b.x
    let box = rect(x0, b.y, w, h)
    backing(box)
    var y = box.maxY - pad
    for s in strs {
        y -= s.size().height
        let dx = b.align == "center" ? (w - s.size().width) / 2 : pad
        s.draw(at: NSPoint(x: box.minX + dx, y: y))
        y -= gap
    }
}

if let p = spec.panel {
    let pad = 18.0, labelW = 330.0, cellW = 66.0, cellGap = 5.0, cellH = 54.0, rowGap = 10.0
    let cellsW = 19 * cellW + 18 * cellGap
    let w = 2 * pad + labelW + cellsW
    let title = p.title.map { text($0, 31, yellow, .bold) }
    let note = p.note.map { text($0, 24, NSColor(white: 0.85, alpha: 1), .medium) }
    let headH = (title.map { $0.size().height + 4 } ?? 0) + (note.map { $0.size().height + 6 } ?? 0)
    let h = 2 * pad + headH + Double(p.rows.count) * cellH + Double(max(p.rows.count - 1, 0)) * rowGap
    let x0 = (W - w) / 2
    let y0 = p.y ?? ((p.bottom ?? H - 10) - h)
    let box = rect(x0, y0, w, h)
    backing(box)
    var top = y0 + pad
    if let t = title { t.draw(at: NSPoint(x: x0 + pad, y: H - top - t.size().height)); top += t.size().height + 4 }
    if let n = note { n.draw(at: NSPoint(x: x0 + pad, y: H - top - n.size().height)); top += n.size().height + 6 }
    let ctx = NSGraphicsContext.current!.cgContext
    for r in p.rows {
        ctx.saveGState()
        ctx.setAlpha(r.active ? 1.0 : 0.4)
        ctx.beginTransparencyLayer(auxiliaryInfo: nil)
        let lab = text(r.label, 25, .white, .bold)
        if let sub = r.sub {
            let s = text(sub, 21, NSColor(white: 0.8, alpha: 1), .medium)
            let lh = lab.size().height + s.size().height
            let ly = top + (cellH - lh) / 2
            lab.draw(at: NSPoint(x: x0 + pad, y: H - ly - lab.size().height))
            s.draw(at: NSPoint(x: x0 + pad, y: H - ly - lab.size().height - s.size().height))
        } else {
            lab.draw(at: NSPoint(x: x0 + pad, y: H - top - (cellH + lab.size().height) / 2))
        }
        for i in 1...19 {
            let cx = x0 + pad + labelW + Double(i - 1) * (cellW + cellGap)
            let cell = rect(cx, top, cellW, cellH)
            let path = NSBezierPath(roundedRect: cell, xRadius: 8, yRadius: 8)
            let chosen = r.chosen.contains(i), done = r.done.contains(i)
            if chosen {
                (done ? green : yellow).set(); path.fill()
                NSColor.white.set(); path.lineWidth = 2; path.stroke()
            } else {
                NSColor(white: 1, alpha: 0.10).set(); path.fill()
                NSColor(white: 1, alpha: 0.28).set(); path.lineWidth = 1.5; path.stroke()
            }
            let num = chosen ? text(done ? "\(i)✓" : "\(i)", 28, .black, .heavy, shadowed: false)
                             : text("\(i)", 22, NSColor(white: 1, alpha: 0.5), .medium, shadowed: false)
            num.draw(at: NSPoint(x: cell.midX - num.size().width / 2, y: cell.midY - num.size().height / 2))
        }
        ctx.endTransparencyLayer()
        ctx.restoreGState()
        top += cellH + rowGap
    }
}
NSGraphicsContext.restoreGraphicsState()
try! rep.representation(using: .png, properties: [:])!.write(to: URL(fileURLWithPath: args[2]))
