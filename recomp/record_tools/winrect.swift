// winrect: what record_run.py needs to know about the screen, as one JSON object on stdout. Read-only; never prompts.
//
//   winrect                 {"access": bool, "displays": [...]}
//   winrect <pid>           ... and "windows": the on-screen windows of that process (bounds in points, top-left origin)
//
// "access" is CGPreflightScreenCaptureAccess(): whether the app that started this process may record the screen
// (System Settings > Privacy & Security > Screen & System Audio Recording). It only reads the setting.
// Build: swiftc -O -o extracted/record/winrect recomp/record_tools/winrect.swift  (record_run.py does it when needed).
import CoreGraphics
import Foundation

var out: [String: Any] = ["access": CGPreflightScreenCaptureAccess()]

var ids = [CGDirectDisplayID](repeating: 0, count: 16)
var n: UInt32 = 0
CGGetActiveDisplayList(16, &ids, &n)
var displays: [[String: Any]] = []
for i in 0..<Int(n) {
    let id = ids[i]
    let b = CGDisplayBounds(id)
    let mode = CGDisplayCopyDisplayMode(id)
    displays.append([
        "index": i, "id": Int(id), "main": CGDisplayIsMain(id) != 0,
        "x": b.origin.x, "y": b.origin.y, "w": b.size.width, "h": b.size.height,
        "pixel_w": mode?.pixelWidth ?? 0, "pixel_h": mode?.pixelHeight ?? 0, "hz": mode?.refreshRate ?? 0,
    ])
}
out["displays"] = displays

if CommandLine.arguments.count > 1, let pid = Int(CommandLine.arguments[1]) {
    var wins: [[String: Any]] = []
    let opts: CGWindowListOption = [.optionOnScreenOnly, .excludeDesktopElements]
    if let list = CGWindowListCopyWindowInfo(opts, kCGNullWindowID) as? [[String: Any]] {
        for w in list {
            guard let owner = w[kCGWindowOwnerPID as String] as? Int, owner == pid,
                  let bd = w[kCGWindowBounds as String] as? [String: Any],
                  let r = CGRect(dictionaryRepresentation: bd as CFDictionary) else { continue }
            wins.append([
                "id": w[kCGWindowNumber as String] as? Int ?? 0, "layer": w[kCGWindowLayer as String] as? Int ?? 0,
                "x": r.origin.x, "y": r.origin.y, "w": r.size.width, "h": r.size.height,
            ])
        }
    }
    out["windows"] = wins
}
let data = try! JSONSerialization.data(withJSONObject: out, options: [.sortedKeys])
print(String(data: data, encoding: .utf8)!)
