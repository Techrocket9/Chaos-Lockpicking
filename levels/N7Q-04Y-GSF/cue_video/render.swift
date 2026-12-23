// The cue graphics for the Magikoopa lock's hand input, drawn over the recording frame by frame.
//
//   ffmpeg -i lock_hand_playable.mp4 -f rawvideo -pix_fmt bgra - | render <timeline.json> | ffmpeg -f rawvideo -pix_fmt bgra ...
//   render <timeline.json> --png <dir> --only f1,f2,... --src s1,s2,...     (test: stdin holds exactly source frames s1,s2,...
//                                                                          in that order; writes <dir>/frame_<f>.png)
//
// stdin: the source video's frames, 1920x1080 BGRA, in order. The timeline (cues.py) says which source frame each output
// frame shows (src_frame; none = the same number), where each landing, window, run and word falls, and the events.
// stdout: the composited frames, 1920x1080 BGRA. Everything is timed from t = frame / 60.
//
// Look: Hallmark "arcade" (the written guide's theme): aubergine ground, lilac-white ink, ember for DOWN held,
// acid for the now line and highlights, hard offset shadows, no blur, no glow. Shapes and words as well as colour:
// a held landing is a filled block with a down triangle, a bounce an open circle.
import AppKit
import CoreGraphics
import CoreText
import Foundation
import ImageIO
import UniformTypeIdentifiers

// MARK: - timeline

struct Landing: Codable { let k: Int; let n: Int; let t: Double; let win_end: Double; let duck: Bool }
struct Run: Codable { let a: Int; let b: Int; let duck: Bool; let n: Int; let cue_t: Double?; let word: String? }
struct Word: Codable { let word: String; let t: Double; let kind: String; let run: Int? }
struct Events: Codable {
    let counter_full: Double; let event: Double; let up_word: Double; let pipe: Double?; let lock_visible: Double
    let door_still: Double; let door_still_end: Double; let goal: Double; let hop: Double; let end: Double
}
struct Timeline: Codable {
    let mode: String; let fps: Int; let frames: Int; let src_frame: [Int]?
    let landings: [Landing]; let runs: [Run]; let words: [Word]; let events: Events; let play_delay: Double?
}

// MARK: - colour (oklch, as the theme states it, to sRGB)

func oklch(_ L: Double, _ C: Double, _ h: Double, _ alpha: Double = 1) -> CGColor {
    let hr = h * .pi / 180, a = C * cos(hr), b = C * sin(hr)
    let l_ = L + 0.3963377774 * a + 0.2158037573 * b
    let m_ = L - 0.1055613458 * a - 0.0638541728 * b
    let s_ = L - 0.0894841775 * a - 1.2914855480 * b
    let l = l_ * l_ * l_, m = m_ * m_ * m_, s = s_ * s_ * s_
    let r = 4.0767416621 * l - 3.3077115913 * m + 0.2309699292 * s
    let g = -1.2684380046 * l + 2.6097574011 * m - 0.3413193965 * s
    let bb = -0.0041960863 * l - 0.7034186147 * m + 1.7076147010 * s
    func enc(_ x: Double) -> CGFloat {
        let c = min(max(x, 0), 1)
        return CGFloat(c <= 0.0031308 ? 12.92 * c : 1.055 * pow(c, 1 / 2.4) - 0.055)
    }
    return CGColor(srgbRed: enc(r), green: enc(g), blue: enc(bb), alpha: CGFloat(alpha))
}

let PAPER = oklch(0.14, 0.04, 312), PAPER2 = oklch(0.185, 0.042, 312), PAPER3 = oklch(0.23, 0.045, 312)
let INK = oklch(0.95, 0.014, 315), INK2 = oklch(0.87, 0.018, 315), MUTED = oklch(0.71, 0.024, 315)
let RULE = oklch(0.34, 0.05, 312)
let EMBER = oklch(0.66, 0.215, 40), ACID = oklch(0.88, 0.195, 115), ACCENT_INK = oklch(0.14, 0.04, 312)
let CRT_R = oklch(0.63, 0.24, 25), CRT_C = oklch(0.78, 0.14, 200), SHADE = oklch(0.08, 0.02, 315)
func withAlpha(_ c: CGColor, _ a: Double) -> CGColor { c.copy(alpha: CGFloat(a))! }

// MARK: - fonts (the guide's fallbacks on this Mac: Impact for Bungee, the system face for Chivo, SF Mono for Silkscreen)

func display(_ size: CGFloat) -> NSFont { NSFont(name: "Impact", size: size)! }
func sans(_ size: CGFloat, _ w: NSFont.Weight = .bold) -> NSFont { NSFont.systemFont(ofSize: size, weight: w) }
func mono(_ size: CGFloat, _ w: NSFont.Weight = .bold) -> NSFont { NSFont.monospacedSystemFont(ofSize: size, weight: w) }

// MARK: - drawing (y grows downward)

let W = 1920, H = 1080
var ctx: CGContext! = nil

func line(_ s: String, _ font: NSFont, _ color: CGColor, kern: CGFloat = 0) -> CTLine {
    var attrs: [NSAttributedString.Key: Any] = [.font: font, .foregroundColor: color]
    if kern != 0 { attrs[.kern] = kern }
    return CTLineCreateWithAttributedString(NSAttributedString(string: s, attributes: attrs))
}
func width(_ l: CTLine) -> CGFloat { CGFloat(CTLineGetTypographicBounds(l, nil, nil, nil)) }
func width(_ s: String, _ font: NSFont) -> CGFloat { width(line(s, font, INK)) }

/// draw text with its baseline at y; align 0 left, 1 centre, 2 right; returns the width
@discardableResult
func text(_ s: String, _ font: NSFont, _ color: CGColor, _ x: CGFloat, _ y: CGFloat, align: Int = 0, split: CGFloat = 0, kern: CGFloat = 0) -> CGFloat {
    let l = line(s, font, color, kern: kern)
    let w = width(l)
    let x0 = align == 0 ? x : (align == 1 ? x - w / 2 : x - w)
    func put(_ ll: CTLine, _ dx: CGFloat) {
        ctx.saveGState()
        ctx.translateBy(x: x0 + dx, y: y)
        ctx.scaleBy(x: 1, y: -1)
        ctx.textPosition = .zero
        CTLineDraw(ll, ctx)
        ctx.restoreGState()
    }
    if split > 0 {   // the theme's RGB split: zero blur, one colour each way
        put(line(s, font, CRT_R, kern: kern), -split)
        put(line(s, font, CRT_C, kern: kern), split)
    }
    put(l, 0)
    return w
}

func rect(_ r: CGRect, fill: CGColor? = nil, stroke: CGColor? = nil, lw: CGFloat = 2, radius: CGFloat = 4) {
    let p = CGPath(roundedRect: r, cornerWidth: radius, cornerHeight: radius, transform: nil)
    if let f = fill { ctx.setFillColor(f); ctx.addPath(p); ctx.fillPath() }
    if let s = stroke {
        let q = CGPath(roundedRect: r.insetBy(dx: lw / 2, dy: lw / 2), cornerWidth: max(radius - lw / 2, 0), cornerHeight: max(radius - lw / 2, 0), transform: nil)
        ctx.setStrokeColor(s); ctx.setLineWidth(lw); ctx.addPath(q); ctx.strokePath()
    }
}

/// a well: the theme's panel (ground step, rule border)
func well(_ r: CGRect, alpha: Double = 0.92) {
    rect(r, fill: withAlpha(PAPER, alpha), stroke: RULE, lw: 2)
}

/// the theme's press surface: a block with a hard acid offset; `press` 0 = up, 1 = fully toward the shadow
func pressBlock(_ r: CGRect, fill: CGColor, border: CGColor, press: Double, shadow: CGFloat = 10) {
    rect(r.offsetBy(dx: shadow, dy: shadow), fill: ACID, radius: 4)
    let d = CGFloat(press) * (shadow - 3)
    rect(r.offsetBy(dx: d, dy: d), fill: fill, stroke: border, lw: 3, radius: 4)
}
/// how far the now block is pressed at t: the state switches on its word's frame (steps(1)), the block's travel
/// takes 5 frames with an ease-out
func pressAmount(_ t: Double, _ j: Int) -> Double {
    let since = t - runStart(j)
    let u = min(max(since / (5.0 / 60.0), 0), 1)
    let e = 1 - pow(1 - u, 3)
    return R[j].duck ? e : 1 - e
}

func downTriangle(cx: CGFloat, cy: CGFloat, size s: CGFloat, color: CGColor) {
    ctx.setFillColor(color)
    ctx.move(to: CGPoint(x: cx - s / 2, y: cy - s * 0.38))
    ctx.addLine(to: CGPoint(x: cx + s / 2, y: cy - s * 0.38))
    ctx.addLine(to: CGPoint(x: cx, y: cy + s * 0.48))
    ctx.closePath(); ctx.fillPath()
}
func upTriangle(cx: CGFloat, cy: CGFloat, size s: CGFloat, color: CGColor) {
    ctx.setFillColor(color)
    ctx.move(to: CGPoint(x: cx - s / 2, y: cy + s * 0.38))
    ctx.addLine(to: CGPoint(x: cx + s / 2, y: cy + s * 0.38))
    ctx.addLine(to: CGPoint(x: cx, y: cy - s * 0.48))
    ctx.closePath(); ctx.fillPath()
}
func leftTriangle(cx: CGFloat, cy: CGFloat, size s: CGFloat, color: CGColor) {
    ctx.setFillColor(color)
    ctx.move(to: CGPoint(x: cx + s * 0.38, y: cy - s / 2))
    ctx.addLine(to: CGPoint(x: cx + s * 0.38, y: cy + s / 2))
    ctx.addLine(to: CGPoint(x: cx - s * 0.48, y: cy))
    ctx.closePath(); ctx.fillPath()
}
func ring(cx: CGFloat, cy: CGFloat, d: CGFloat, lw: CGFloat, color: CGColor) {
    ctx.setStrokeColor(color); ctx.setLineWidth(lw)
    ctx.strokeEllipse(in: CGRect(x: cx - d / 2 + lw / 2, y: cy - d / 2 + lw / 2, width: d - lw, height: d - lw))
}

// MARK: - the plan at time t

let tl: Timeline = {
    let path = CommandLine.arguments[1]
    return try! JSONDecoder().decode(Timeline.self, from: Data(contentsOf: URL(fileURLWithPath: path)))
}()
let L = tl.landings, R = tl.runs, EV = tl.events
let follow = tl.mode == "follow"
let EPS = 1e-6

/// start of run j's state (its word's onset; run 0 without a word starts at once)
func runStart(_ j: Int) -> Double { R[j].cue_t ?? -1e9 }
/// the run whose state the player should be in at t (nil before the first one starts)
func runAt(_ t: Double) -> Int? {
    var j: Int? = nil
    for i in 0..<R.count where t + EPS >= runStart(i) { j = i }
    return j
}
/// the first landing whose window has not ended
func nextLanding(_ t: Double) -> Int { L.firstIndex { t + EPS < $0.win_end } ?? L.count }
/// the landing whose window is open at t (its frames: landing frame .. landing frame + 6)
func openLanding(_ t: Double) -> Int? { L.firstIndex { t + EPS >= $0.t && t + EPS < $0.win_end } }

// MARK: - pre-rendered sheet

let SHEET = CGRect(x: 1500, y: 132, width: 396, height: 760)
let CELL_W: CGFloat = 29, CELL_H: CGFloat = 38, GAP: CGFloat = 4, SHEET_X0: CGFloat = 1500 + 56, SHEET_Y0: CGFloat = 132 + 66
func cellRect(_ k: Int) -> CGRect {
    let r = k / 10, c = k % 10
    let extra: CGFloat = r >= 8 ? 6 : 0          // a gap after row 8, as the guide groups the sheet in halves
    return CGRect(x: SHEET_X0 + CGFloat(c) * (CELL_W + GAP), y: SHEET_Y0 + CGFloat(r) * (CELL_H + GAP) + extra, width: CELL_W, height: CELL_H)
}
func drawCell(_ k: Int, dim: Bool) {
    let r = cellRect(k)
    if L[k].duck {
        rect(r, fill: withAlpha(EMBER, dim ? 0.30 : 1), radius: 3)
        downTriangle(cx: r.midX, cy: r.midY + 1, size: 15, color: withAlpha(ACCENT_INK, dim ? 0.5 : 1))
    } else {
        rect(r, fill: withAlpha(PAPER2, dim ? 0.5 : 1), stroke: withAlpha(RULE, dim ? 0.6 : 1), lw: 2, radius: 3)
        ring(cx: r.midX, cy: r.midY, d: 15, lw: 2.5, color: withAlpha(MUTED, dim ? 0.45 : 1))
    }
}
func drawSheet(_ t: Double) {
    well(SHEET)
    text("The sheet", sans(25, .heavy), INK, SHEET.minX + 18, SHEET.minY + 36)
    text("16 rows of 10", sans(19, .semibold), MUTED, SHEET.maxX - 18, SHEET.minY + 36, align: 2)
    let kn = nextLanding(t)
    for r in 0..<16 {
        let cr = cellRect(r * 10)
        text("\(r * 10 + 1)", mono(17, .bold), r == kn / 10 ? INK : MUTED, SHEET.minX + 44, cr.midY + 6, align: 2)
    }
    for k in 0..<L.count { drawCell(k, dim: k < kn) }
    if kn < L.count {
        let r = cellRect(kn).insetBy(dx: -4, dy: -4)
        rect(r.offsetBy(dx: 4, dy: 4), fill: ACID, radius: 4)
        drawCell(kn, dim: false)
        rect(r, stroke: ACID, lw: 3, radius: 4)
    }
}

// MARK: - the lane: landings move right to left and cross the now line on their landing frame

let LANE = CGRect(x: 344, y: 982, width: 1552, height: 92)
let NOW_X: CGFloat = 438
let PX_PER_S: CGFloat = 240
func laneX(_ tt: Double, _ t: Double) -> CGFloat { NOW_X + CGFloat(tt - t) * PX_PER_S }

func drawLane(_ t: Double) {
    well(LANE, alpha: 0.93)
    rect(CGRect(x: LANE.minX + 2, y: LANE.minY + 2, width: NOW_X - LANE.minX - 2, height: LANE.height - 4), fill: withAlpha(SHADE, 0.7), radius: 2)
    ctx.saveGState()
    ctx.clip(to: LANE.insetBy(dx: 2, dy: 2))
    let barTop: CGFloat = LANE.minY + 30, barH: CGFloat = 34, cy = barTop + barH / 2
    // hold bars: from the word that says "Down" to the one that says "Release" (when DOWN is to be held)
    for (j, r) in R.enumerated() where r.duck {
        guard let s = r.cue_t else { continue }
        let e = j + 1 < R.count ? (R[j + 1].cue_t ?? s) : L[r.b].win_end + 0.25
        let x0 = laneX(s, t), x1 = laneX(e, t)
        if x1 < LANE.minX || x0 > LANE.maxX { continue }
        rect(CGRect(x: x0, y: barTop, width: x1 - x0, height: barH), fill: EMBER, radius: 3)
    }
    // the words, where they will be said
    for w in tl.words where w.kind != "finish" {
        let x = laneX(w.t, t)
        if x < LANE.minX - 120 || x > LANE.maxX + 10 { continue }
        let col = w.word == "Down" ? EMBER : INK2
        ctx.setFillColor(col); ctx.fill(CGRect(x: x - 1, y: LANE.minY + 6, width: 2, height: 22))
        text(w.word.uppercased(), sans(15, .heavy), col, x + 5, LANE.minY + 22)
    }
    // landings
    for l in L {
        let x = laneX(l.t, t)
        if x < LANE.minX - 30 || x > LANE.maxX + 30 { continue }
        let xe = laneX(l.win_end, t)
        let open = t + EPS >= l.t && t + EPS < l.win_end
        ctx.setFillColor(open ? ACID : withAlpha(ACID, 0.55))
        ctx.fill(CGRect(x: x, y: LANE.maxY - 12, width: max(xe - x, 2), height: 5))   // the 7-update window
        if l.duck { downTriangle(cx: x, cy: cy + 1, size: 24, color: ACCENT_INK) }
        else { ring(cx: x, cy: cy, d: 25, lw: 3.5, color: INK) }
        text("\(l.n)", mono(14, .bold), open ? ACID : MUTED, x, LANE.maxY - 17, align: 1)
    }
    ctx.restoreGState()
    // what has passed is dimmed (all but the 16 px next to the line, where the landing being read sits)
    rect(CGRect(x: LANE.minX + 2, y: LANE.minY + 2, width: NOW_X - 16 - LANE.minX - 2, height: LANE.height - 4), fill: withAlpha(SHADE, 0.6), radius: 2)
    // the now line
    let hit = openLanding(t) != nil
    ctx.setFillColor(ACID)
    ctx.fill(CGRect(x: NOW_X - (hit ? 4 : 2), y: LANE.minY - 14, width: hit ? 8 : 4, height: LANE.height + 14))
    text("NOW", sans(22, .black), ACID, NOW_X - 8, LANE.minY - 4, align: 2)
    if hit { rect(CGRect(x: NOW_X - 22, y: LANE.minY + 22, width: 44, height: 50), stroke: ACID, lw: 3, radius: 4) }
}

// MARK: - the now panel: what to do with DOWN right now, how long it lasts, where in the 160

let PANEL = CGRect(x: 24, y: 132, width: 684, height: 590)
func drawNow(_ t: Double, _ j: Int) {
    well(PANEL)
    let r = R[j]
    text("Down button, now", sans(26, .heavy), MUTED, PANEL.minX + 24, PANEL.minY + 44)
    if let k = openLanding(t) {   // the game is reading DOWN for this landing: keep it as it is
        let tag = CGRect(x: PANEL.maxX - 318, y: PANEL.minY + 16, width: 294, height: 38)
        rect(tag, fill: ACID, radius: 3)
        text("LANDING \(L[k].n): NO CHANGE", sans(20, .black), ACCENT_INK, tag.midX, tag.minY + 27, align: 1)
    }
    let block = CGRect(x: PANEL.minX + 24, y: PANEL.minY + 66, width: PANEL.width - 58, height: 230)
    let pa = runStart(j) > -1e8 ? pressAmount(t, j) : (r.duck ? 1 : 0)
    if r.duck {
        pressBlock(block, fill: EMBER, border: INK, press: pa)
        let b = block.offsetBy(dx: CGFloat(pa) * 7, dy: CGFloat(pa) * 7)
        downTriangle(cx: b.minX + 92, cy: b.midY + 4, size: 104, color: ACCENT_INK)
        text("HOLD", display(118), ACCENT_INK, b.minX + 176, b.midY + 42)
        text("DOWN", display(52), ACCENT_INK, b.maxX - 26, b.midY + 42, align: 2)
    } else {
        pressBlock(block, fill: PAPER2, border: INK, press: pa)
        let b = block.offsetBy(dx: CGFloat(pa) * 7, dy: CGFloat(pa) * 7)
        ring(cx: b.minX + 92, cy: b.midY, d: 100, lw: 11, color: INK)
        text("RELEASED", display(104), INK, b.minX + 176, b.midY + 37, split: 2.5)
    }
    // how many landings this state still lasts (windows not yet over)
    let kn = nextLanding(t)
    let first = max(r.a, kn)
    let left = max(0, r.b - first + 1)
    let y0 = PANEL.minY + 352
    text("\(left)", mono(92, .bold), r.duck ? EMBER : ACID, PANEL.minX + 24, y0 + 64)
    let what = r.duck ? "DOWN held" : "DOWN released"
    let nextWord = j + 1 < R.count ? (R[j + 1].word ?? "").uppercased() : ""
    let msg: String
    if left == 0 { msg = nextWord.isEmpty ? "that was the last landing" : "next: \(nextWord)" }
    else if left == 1 { msg = j + 1 < R.count ? "landing to go, then change" : "landing to go: the last one" }
    else { msg = "landings to go, \(what)" }
    text(msg, sans(28, .bold), INK, PANEL.minX + 92 + (left >= 10 ? 52 : 0), y0 + 26)
    // pips: one per landing of the run (up to 8), the ones still to come filled
    let n = r.n, pw: CGFloat = 30, pg: CGFloat = 8
    for i in 0..<n {
        let x = PANEL.minX + 94 + CGFloat(i) * (pw + pg) + (left >= 10 ? 52 : 0)
        let pr = CGRect(x: x, y: y0 + 40, width: pw, height: 24)
        let todo = r.a + i >= first
        if r.duck { rect(pr, fill: todo ? EMBER : nil, stroke: todo ? EMBER : RULE, lw: 2, radius: 3) }
        else { rect(pr, fill: todo ? INK2 : nil, stroke: todo ? INK2 : RULE, lw: 2, radius: 3) }
    }
    // the landing number and its place on the sheet
    ctx.setFillColor(RULE); ctx.fill(CGRect(x: PANEL.minX + 24, y: PANEL.minY + 456, width: PANEL.width - 48, height: 2))
    let shown = min(kn, L.count - 1)
    text("Landing", sans(26, .heavy), MUTED, PANEL.minX + 24, PANEL.minY + 500)
    let w1 = text("\(shown + 1)", mono(76, .bold), ACID, PANEL.minX + 24, PANEL.minY + 568)
    text("/ 160", mono(34, .bold), INK2, PANEL.minX + 34 + w1, PANEL.minY + 566)
    text("row \(shown / 10 + 1) of 16", sans(27, .bold), INK, PANEL.maxX - 24, PANEL.minY + 530, align: 2)
    text("column \(shown % 10 + 1) of 10", sans(27, .bold), INK, PANEL.maxX - 24, PANEL.minY + 566, align: 2)
}

// MARK: - banners and cards

let BANNER = CGRect(x: 596, y: 28, width: 708, height: 76)
func drawReminder() {
    rect(BANNER, fill: withAlpha(PAPER, 0.92), stroke: EMBER, lw: 3)
    text("NEVER PRESS JUMP (SWIM)", sans(27, .black), INK, BANNER.minX + 22, BANNER.minY + 34)
    text("NEVER PRESS UP BEFORE 15/15", sans(27, .black), INK, BANNER.minX + 22, BANNER.minY + 66)
    text("either one", sans(21, .semibold), MUTED, BANNER.maxX - 20, BANNER.minY + 34, align: 2)
    text("ends the attempt", sans(21, .semibold), MUTED, BANNER.maxX - 20, BANNER.minY + 62, align: 2)
}

let INTRO = CGRect(x: 1176, y: 132, width: 720, height: 420)
func drawIntro(_ t: Double) {
    well(INTRO)
    text("MAGIKOOPA LOCK", display(70), INK, INTRO.minX + 28, INTRO.minY + 92, split: 2.5)
    text("Hand input: 160 landings, DOWN held or not", sans(28, .bold), INK2, INTRO.minX + 30, INTRO.minY + 140)
    ctx.setFillColor(RULE); ctx.fill(CGRect(x: INTRO.minX + 28, y: INTRO.minY + 166, width: INTRO.width - 56, height: 2))
    let atPipe = EV.pipe.map { t + EPS >= $0 } ?? false
    if !atPipe {
        text("This route is only the way there.", sans(30, .heavy), INK, INTRO.minX + 30, INTRO.minY + 216)
        text("It does not change the password: take your time.", sans(26, .semibold), INK2, INTRO.minX + 30, INTRO.minY + 254)
        text("Then go down the last pipe", sans(30, .heavy), INK, INTRO.minX + 30, INTRO.minY + 318)
        text("and press nothing.", sans(30, .heavy), ACID, INTRO.minX + 30, INTRO.minY + 356)
    } else {
        text("Last pipe: now let go", sans(36, .heavy), INK, INTRO.minX + 30, INTRO.minY + 222)
        text("and press nothing.", sans(36, .heavy), ACID, INTRO.minX + 30, INTRO.minY + 268)
        text("Mario sinks onto the note block by himself;", sans(25, .semibold), INK2, INTRO.minX + 30, INTRO.minY + 322)
        text("the voice and the tick then count every landing.", sans(25, .semibold), INK2, INTRO.minX + 30, INTRO.minY + 356)
    }
}

/// at 15/15: UP for the door (a narrow panel over the rock wall at the left, so the grid's last moments stay visible)
let FIN = CGRect(x: 16, y: 132, width: 304, height: 592)
func drawHoldUp() {
    rect(FIN.offsetBy(dx: 8, dy: 8), fill: ACID)
    rect(FIN, fill: EMBER, stroke: INK, lw: 3)
    text("15/15", mono(64, .bold), ACCENT_INK, FIN.midX, FIN.minY + 86, align: 1)
    upTriangle(cx: FIN.midX, cy: FIN.minY + 218, size: 120, color: ACCENT_INK)
    text("HOLD", display(92), ACCENT_INK, FIN.midX, FIN.minY + 380, align: 1)
    text("UP", display(150), ACCENT_INK, FIN.midX, FIN.minY + 540, align: 1)
}
let GOAL = CGRect(x: 60, y: 330, width: 900, height: 250)
func drawGoal() {
    rect(GOAL.offsetBy(dx: 8, dy: 8), fill: ACID)
    rect(GOAL, fill: withAlpha(PAPER, 0.94), stroke: INK, lw: 3)
    leftTriangle(cx: GOAL.minX + 88, cy: GOAL.minY + 86, size: 92, color: ACID)
    text("WALK LEFT", display(92), INK, GOAL.minX + 160, GOAL.minY + 122, split: 2.5)
    text("then jump onto the pole", sans(44, .heavy), INK, GOAL.minX + 160, GOAL.minY + 190)
    text("from its base block (any jump is fine now)", sans(27, .semibold), INK2, GOAL.minX + 160, GOAL.minY + 228)
}

/// the play-along's first frame: pause here; press play when Mario first lands on the note block
func drawHold() {
    ctx.setFillColor(PAPER); ctx.fill(CGRect(x: 0, y: 0, width: W, height: H))
    // screen texture of the theme (static scanlines, under no running text): a faint band behind the title
    rect(CGRect(x: 0, y: 0, width: W, height: 300), fill: PAPER2, radius: 0)
    ctx.setFillColor(withAlpha(SHADE, 0.22))
    var y: CGFloat = 0
    while y < 300 { ctx.fill(CGRect(x: 0, y: y + 2, width: CGFloat(W), height: 1)); y += 3 }
    text("Play-along · Magikoopa lock N7Q-04Y-GSF", sans(30, .heavy), ACID, 96, 96)
    text("PAUSE HERE. PRESS PLAY WHEN", display(84), INK, 96, 196, split: 3)
    text("MARIO FIRST LANDS ON THE NOTE BLOCK.", display(84), INK, 96, 278)
    let rows: [(String, String)] = [
        ("1", "Play the course to the last pipe. The route does not change the password."),
        ("2", "Go down the last pipe, then let go of everything and press nothing."),
        ("3", "This screen is the sync point: press play the instant Mario first touches the block."),
        ("", "A quarter of a second early or late still works. Use the speaker or wired headphones."),
        ("4", "Follow the voice: \"Down\" = press and hold DOWN now, \"Release\" = let go now."),
        ("", "Ticks fall on the landings: low tick = a held landing, high tick = a bounce."),
        ("5", "In the lock never press jump (swim), and never UP before the counter reads 15/15."),
        ("6", "At 15/15 (the voice says \"Up\"): hold UP for the door, walk left, jump onto the pole."),
    ]
    var yy: CGFloat = 404
    for (n, s) in rows {
        if !n.isEmpty {
            rect(CGRect(x: 96, y: yy - 40, width: 52, height: 52), fill: n == "3" ? EMBER : PAPER3, stroke: n == "3" ? INK : RULE, lw: 2)
            text(n, mono(34, .bold), n == "3" ? ACCENT_INK : INK, 122, yy - 2, align: 1)
            text(s, sans(36, .bold), INK, 176, yy)
            yy += 66
        } else {
            text(s, sans(29, .semibold), INK2, 176, yy - 16)
            yy += 50
        }
    }
    rect(CGRect(x: 96, y: 958, width: 1728, height: 4), fill: RULE, radius: 0)
    text("The lock counts from Mario's first landing: 160 landings once a second, then the switch.", sans(28, .semibold), MUTED, 96, 1010)
}

// MARK: - one frame

func drawFrame(_ f: Int) {
    let t = Double(f) / Double(tl.fps)
    if !follow && f == 0 { drawHold(); return }
    let lockOn = t + EPS >= EV.lock_visible || !follow
    let full = t + EPS >= EV.counter_full
    // before the lock: the intro card, nothing else timed
    let pipeOn = EV.pipe.map { t + EPS >= $0 } ?? true
    if follow && !lockOn {
        drawIntro(t)
        if pipeOn { drawReminder() }
        return
    }
    if !full { drawReminder() }
    if !full, let j = runAt(t) { drawNow(t, j) }     // (after the last landing it reads "that was the last landing")
    if !full { drawSheet(t) }
    if !full || t < EV.counter_full + 1.5 { drawLane(t) }
    if full && t < EV.door_still { drawHoldUp() }
    if t + EPS >= EV.door_still && t < EV.hop + 0.5 { drawGoal() }
}

// MARK: - main: read source frames, draw, write

let args = CommandLine.arguments
var pngDir: String? = nil
var only: [Int] = []
var srcList: [Int] = []
var i = 2
while i < args.count {
    switch args[i] {
    case "--png": pngDir = args[i + 1]; i += 2
    case "--only": only = args[i + 1].split(separator: ",").map { Int($0)! }; i += 2
    case "--src": srcList = args[i + 1].split(separator: ",").map { Int($0)! }; i += 2
    default: fatalError("unknown argument \(args[i])")
    }
}
let bpr = W * 4
let frameBytes = bpr * H
let buf = UnsafeMutableRawPointer.allocate(byteCount: frameBytes, alignment: 64)
let srgb = CGColorSpace(name: CGColorSpace.sRGB)!
ctx = CGContext(data: buf, width: W, height: H, bitsPerComponent: 8, bytesPerRow: bpr, space: srgb,
                bitmapInfo: CGImageAlphaInfo.premultipliedFirst.rawValue | CGBitmapInfo.byteOrder32Little.rawValue)!
ctx.translateBy(x: 0, y: CGFloat(H)); ctx.scaleBy(x: 1, y: -1)
ctx.setShouldAntialias(true); ctx.setAllowsFontSmoothing(false); ctx.interpolationQuality = .high

func readFrame(into p: UnsafeMutableRawPointer) -> Bool {
    var got = 0
    while got < frameBytes {
        let n = read(0, p + got, frameBytes - got)
        if n <= 0 { return false }
        got += n
    }
    return true
}
func writeFrame() {
    var put = 0
    while put < frameBytes {
        let n = write(1, buf + put, frameBytes - put)
        if n <= 0 { fatalError("stdout closed") }
        put += n
    }
}
func srcOf(_ f: Int) -> Int { tl.src_frame?[f] ?? f }

let held = UnsafeMutableRawPointer.allocate(byteCount: frameBytes, alignment: 64)   // the last source frame read
var heldIndex = -1
if let dir = pngDir {
    // test mode: stdin holds exactly the source frames in srcList (ascending)
    var pos = 0
    for f in only {
        let s = srcOf(f)
        while heldIndex != s {
            guard pos < srcList.count, readFrame(into: held) else { fatalError("source frame \(s) not in the input") }
            heldIndex = srcList[pos]; pos += 1
        }
        memcpy(buf, held, frameBytes)
        drawFrame(f)
        let img = ctx.makeImage()!
        let url = URL(fileURLWithPath: "\(dir)/frame_\(f).png")
        let dest = CGImageDestinationCreateWithURL(url as CFURL, UTType.png.identifier as CFString, 1, nil)!
        CGImageDestinationAddImage(dest, img, nil)
        CGImageDestinationFinalize(dest)
    }
} else {
    var srcPos = -1
    for f in 0..<tl.frames {
        let s = srcOf(f)
        precondition(s >= heldIndex, "source frames must not go backwards")
        while srcPos < s {
            guard readFrame(into: held) else { fatalError("source ended at frame \(srcPos + 1), needed \(s)") }
            srcPos += 1
        }
        heldIndex = s
        memcpy(buf, held, frameBytes)
        drawFrame(f)
        writeFrame()
    }
}
