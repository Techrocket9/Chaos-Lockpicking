// wincap: record ONE window of one process to a .mov, with ScreenCaptureKit's single-window filter.
//
//   wincap <pid> <out.mov> [looks per second, default 120] [seconds to wait for the window, default 40]
//          [height of the window's content in points: the rows above it (the title bar) are not compared]
//
// Only that window's own content is captured: what is in front of it, behind it or beside it on the desktop never
// reaches the file (unlike a capture of a screen region, which records whatever is on top). The window may be covered.
// The window is looked at up to <looks per second> times (the display's refresh rate: a game that presents 60 frames
// a second on a 120 Hz display does not always land on every other refresh). A look is stored, with its capture
// timestamp (host uptime), only if its pixels differ from the last stored one (an exact comparison of the raw
// picture, before any encoding); the others are counted as repeats. So the file holds each picture the window showed
// exactly once, at the time it appeared. H.264 at a high bit rate from the hardware encoder: an intermediate for
// record_run.py, which gives every picture its own 1/60 s frame.
//
// Stops on "q" or end of input on stdin, on SIGINT / SIGTERM, or when the stream ends (the window is gone).
// <out.mov>.looks.txt lists every look: its timestamp and 1 if its picture was stored, 0 if it was a repeat.
// One JSON object per line on stdout: {"event": "started", ...}, {"event": "first_frame", "pts": <host uptime, s>},
// {"event": "done", ...counts...}, or {"error": "..."}.
// Exit: 0 written, 2 usage, 3 no screen-recording permission (only read, never asked for), 4 nothing recorded.
// Build: swiftc -O -target <arch>-apple-macos14.0 -o extracted/record/wincap recomp/record_tools/wincap.swift
import AVFoundation
import CoreGraphics
import CoreMedia
import Foundation
import ScreenCaptureKit

let outLock = NSLock()
func emit(_ d: [String: Any]) {
    let data = try! JSONSerialization.data(withJSONObject: d, options: [.sortedKeys])
    outLock.lock()
    FileHandle.standardOutput.write(data)
    FileHandle.standardOutput.write(Data([0x0a]))
    outLock.unlock()
}
func fail(_ code: Int32, _ msg: String) -> Never { emit(["error": msg]); exit(code) }

final class Recorder: NSObject, SCStreamOutput, SCStreamDelegate {
    let writer: AVAssetWriter
    let input: AVAssetWriterInput
    let adaptor: AVAssetWriterInputPixelBufferAdaptor
    var stream: SCStream?
    let lock = NSLock()
    var started = false, finished = false
    var first = CMTime.invalid, last = CMTime.invalid
    var frames = 0, idle = 0, other = 0, notReady = 0, failedAppend = 0, repeats = 0, late = 0
    var maxGap = 0.0
    var prev: UnsafeMutableRawPointer?
    var prevRows = 0, prevRowBytes = 0
    var lastLook = CMTime.invalid
    var looks = [(Double, Bool)]()
    var looksURL: URL?
    var skipTop = 0        // rows left out of the comparison (the title bar)
    var lookSlot = 1.0 / 120

    init(url: URL, width: Int, height: Int) throws {
        try? FileManager.default.removeItem(at: url)
        writer = try AVAssetWriter(outputURL: url, fileType: .mov)
        let settings: [String: Any] = [
            AVVideoCodecKey: AVVideoCodecType.h264, AVVideoWidthKey: width, AVVideoHeightKey: height,
            AVVideoColorPropertiesKey: [AVVideoColorPrimariesKey: AVVideoColorPrimaries_ITU_R_709_2,
                                        AVVideoTransferFunctionKey: AVVideoTransferFunction_ITU_R_709_2,
                                        AVVideoYCbCrMatrixKey: AVVideoYCbCrMatrix_ITU_R_709_2],
            AVVideoCompressionPropertiesKey: [AVVideoAverageBitRateKey: 80_000_000, AVVideoExpectedSourceFrameRateKey: 60,
                                              AVVideoMaxKeyFrameIntervalKey: 60, AVVideoAllowFrameReorderingKey: false,
                                              AVVideoProfileLevelKey: AVVideoProfileLevelH264HighAutoLevel],
        ]
        input = AVAssetWriterInput(mediaType: .video, outputSettings: settings)
        input.expectsMediaDataInRealTime = true
        adaptor = AVAssetWriterInputPixelBufferAdaptor(assetWriterInput: input, sourcePixelBufferAttributes: [
            kCVPixelBufferPixelFormatTypeKey as String: kCVPixelFormatType_32BGRA,
            kCVPixelBufferWidthKey as String: width, kCVPixelBufferHeightKey as String: height,
        ])
        writer.add(input)
        if !writer.startWriting() { throw writer.error ?? NSError(domain: "wincap", code: 1) }
    }

    func stream(_ stream: SCStream, didOutputSampleBuffer sb: CMSampleBuffer, of type: SCStreamOutputType) {
        guard type == .screen, sb.isValid else { return }
        var status = SCFrameStatus.complete
        if let arr = CMSampleBufferGetSampleAttachmentsArray(sb, createIfNecessary: false) as? [[SCStreamFrameInfo: Any]],
           let raw = arr.first?[.status] as? Int, let s = SCFrameStatus(rawValue: raw) { status = s }
        lock.lock(); defer { lock.unlock() }
        if finished { return }
        if status == .idle { idle += 1; return }
        guard status == .complete, let px = CMSampleBufferGetImageBuffer(sb) else { other += 1; return }
        let pts = CMSampleBufferGetPresentationTimeStamp(sb)
        if lastLook.isValid && (pts - lastLook).seconds > 1.5 * lookSlot { late += 1 }
        lastLook = pts
        // the same picture as the last stored one? (raw pixels, row by row, below the title bar)
        CVPixelBufferLockBaseAddress(px, .readOnly)
        defer { CVPixelBufferUnlockBaseAddress(px, .readOnly) }
        guard let base = CVPixelBufferGetBaseAddress(px) else { other += 1; return }
        let bpr = CVPixelBufferGetBytesPerRow(px)
        let rowBytes = min(bpr, CVPixelBufferGetWidth(px) * 4), rows = max(0, CVPixelBufferGetHeight(px) - skipTop)
        var changed = true
        if let p = prev, prevRows == rows, prevRowBytes == rowBytes {
            changed = false
            for r in 0..<rows where memcmp(p + r * rowBytes, base + (skipTop + r) * bpr, rowBytes) != 0 { changed = true; break }
        } else {
            prev?.deallocate()
            prev = UnsafeMutableRawPointer.allocate(byteCount: max(1, rows * rowBytes), alignment: 16)
            prevRows = rows; prevRowBytes = rowBytes
        }
        looks.append((pts.seconds, changed))
        if !changed { repeats += 1; return }
        for r in 0..<rows { memcpy(prev! + r * rowBytes, base + (skipTop + r) * bpr, rowBytes) }
        if !started {
            started = true; first = pts
            writer.startSession(atSourceTime: pts)
            emit(["event": "first_frame", "pts": pts.seconds])
        }
        if !input.isReadyForMoreMediaData { notReady += 1; return }
        if adaptor.append(px, withPresentationTime: pts) {
            if last.isValid { maxGap = max(maxGap, (pts - last).seconds) }
            frames += 1; last = pts
        } else { failedAppend += 1 }
    }

    func stream(_ stream: SCStream, didStopWithError error: Error) { finish("the stream ended: \(error.localizedDescription)") }

    func finish(_ reason: String) {
        lock.lock()
        if finished { lock.unlock(); return }
        finished = true
        let was = started
        lock.unlock()
        Task {
            try? await self.stream?.stopCapture()
            if was {
                self.input.markAsFinished()
                await self.writer.finishWriting()
            } else { self.writer.cancelWriting() }
            if let u = self.looksURL {
                let text = self.looks.map { String(format: "%.6f %d", $0.0, $0.1 ? 1 : 0) }.joined(separator: "\n") + "\n"
                try? text.write(to: u, atomically: true, encoding: .utf8)
            }
            emit(["event": "done", "reason": reason, "frames": self.frames, "idle": self.idle, "other": self.other,
                  "repeats": self.repeats, "late_looks": self.late,
                  "encoder_not_ready": self.notReady, "append_failed": self.failedAppend,
                  "first_pts": was ? self.first.seconds : 0, "last_pts": self.last.isValid ? self.last.seconds : 0,
                  "longest_gap": self.maxGap, "writer_error": self.writer.error.map { "\($0)" } ?? ""])
            exit(was && self.writer.status == .completed ? 0 : 4)
        }
    }
}

let args = CommandLine.arguments
guard args.count >= 3, let pid = Int32(args[1]) else { fail(2, "usage: wincap <pid> <out.mov> [max fps] [wait seconds]") }
let outURL = URL(fileURLWithPath: args[2])
let maxFps = args.count > 3 ? (Int32(args[3]) ?? 120) : 120
let waitFor = args.count > 4 ? (Double(args[4]) ?? 40) : 40
let contentPoints = args.count > 5 ? (Double(args[5]) ?? 0) : 0
_ = CGMainDisplayID()  // (a command-line tool has no window-server connection until a CoreGraphics call makes one;
                       // ScreenCaptureKit asserts without it)
if !CGPreflightScreenCaptureAccess() { fail(3, "no screen-recording permission for the app this was started from") }

var recorder: Recorder?
var stopAsked = false

Task {
    do {
        var win: SCWindow?
        var lastFrame = CGRect.zero
        var same = 0
        let deadline = Date().addingTimeInterval(waitFor)
        while Date() < deadline && !stopAsked {
            let content = try await SCShareableContent.excludingDesktopWindows(false, onScreenWindowsOnly: true)
            let ws = content.windows.filter { $0.owningApplication?.processID == pid && $0.windowLayer == 0 && $0.frame.width >= 320 }
            if let w = ws.max(by: { $0.frame.width * $0.frame.height < $1.frame.width * $1.frame.height }) {
                same = w.frame == lastFrame ? same + 1 : 0
                lastFrame = w.frame
                if same >= 2 { win = w; break }
            }
            try await Task.sleep(nanoseconds: 100_000_000)
        }
        guard let w = win else { fail(4, "process \(pid) has no window on screen") }
        let filter = SCContentFilter(desktopIndependentWindow: w)
        let scale = Double(filter.pointPixelScale)
        let cfg = SCStreamConfiguration()
        cfg.width = Int((Double(w.frame.width) * scale).rounded())
        cfg.height = Int((Double(w.frame.height) * scale).rounded())
        cfg.minimumFrameInterval = CMTime(value: 1, timescale: maxFps)
        cfg.pixelFormat = kCVPixelFormatType_32BGRA
        cfg.colorSpaceName = CGColorSpace.sRGB
        cfg.showsCursor = false
        cfg.scalesToFit = false
        cfg.queueDepth = 8
        cfg.capturesAudio = false
        cfg.ignoreShadowsSingleWindow = true
        let rec = try Recorder(url: outURL, width: cfg.width, height: cfg.height)
        rec.lookSlot = 1.0 / Double(maxFps)
        rec.looksURL = URL(fileURLWithPath: outURL.path + ".looks.txt")
        if contentPoints > 0 { rec.skipTop = max(0, Int(((Double(w.frame.height) - contentPoints) * scale).rounded())) }
        let stream = SCStream(filter: filter, configuration: cfg, delegate: rec)
        try stream.addStreamOutput(rec, type: .screen, sampleHandlerQueue: DispatchQueue(label: "wincap.frames"))
        rec.stream = stream
        recorder = rec
        try await stream.startCapture()
        emit(["event": "started", "window_id": Int(w.windowID), "x": Double(w.frame.origin.x), "y": Double(w.frame.origin.y),
              "w": Double(w.frame.width), "h": Double(w.frame.height), "scale": scale, "width": cfg.width, "height": cfg.height,
              "max_fps": Int(maxFps), "skip_top": rec.skipTop])
        if stopAsked { rec.finish("asked to stop") }
    } catch { fail(4, "\(error)") }
}

func stop(_ why: String) {
    stopAsked = true
    if let r = recorder { r.finish(why) }
}
signal(SIGINT, SIG_IGN)
signal(SIGTERM, SIG_IGN)
let sources: [DispatchSourceSignal] = [SIGINT, SIGTERM].map { s in
    let src = DispatchSource.makeSignalSource(signal: s, queue: .main)
    src.setEventHandler { stop("signal") }
    src.resume()
    return src
}
FileHandle.standardInput.readabilityHandler = { h in
    let d = h.availableData
    if d.isEmpty || d.contains(UInt8(ascii: "q")) {
        h.readabilityHandler = nil
        DispatchQueue.main.async { stop("asked to stop") }
    }
}
dispatchMain()
