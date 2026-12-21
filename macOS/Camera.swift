import AVFoundation
import AppKit
import Network
import SwiftUI
import VideoToolbox

let directory = "C:\\Program Files\\UTMCamera\\"
func guest(_ arguments: [String], _ data: Data? = nil) throws -> String {
  let proc = Process()
  let output = Pipe()
  let input = Pipe()
  proc.executableURL = URL(fileURLWithPath: "/Applications/UTM.app/Contents/MacOS/utmctl")
  proc.arguments = arguments
  proc.standardError = output
  proc.standardOutput = output
  if data != nil { proc.standardInput = input }
  try proc.run()
  if let d = data {
    input.fileHandleForWriting.write(d)
    input.fileHandleForWriting.closeFile()
  }
  let info = String(decoding: output.fileHandleForReading.readDataToEndOfFile(), as: UTF8.self)
  proc.waitUntilExit()
  if proc.terminationStatus != 0 {
    throw NSError(
      domain: "UTMCamera", code: 1,
      userInfo: [
        NSLocalizedDescriptionKey: info.isEmpty ? "Start Windows in UTM and try again." : info
      ])
  }
  return info
}
final class Link: NSObject, AVCaptureVideoDataOutputSampleBufferDelegate, @unchecked Sendable {
  let vm: String
  init(vm: String) {
    self.vm = vm
    super.init()
  }
  let q = DispatchQueue(label: "UTMCamera.capture", qos: .userInitiated)
  var scaler: VTPixelTransferSession?, target: CVPixelBuffer?
  var active = true, waiting = false, latest = 0.0, ip = ""
  var listener: NWListener?, peer: NWConnection?, capture: AVCaptureSession?
  var change: (String, Bool) -> Void = { _, _ in }
  func begin() {
    AVCaptureDevice.requestAccess(for: .video) { [weak self] allowed in
      self?.q.async { [weak self] in
        guard let self, self.active else { return }
        if !allowed {
          self.end("Allow UTM Camera in System Settings → Privacy & Security → Camera.")
          return
        }
        self.connect()
      }
    }
  }
  func connect() {
    do {
      let list = try guest(["ip-address", vm])
      guard let addr = list.split(separator: "\n").first(where: { $0.hasPrefix("192.168.64.") })
      else {
        end("Start Windows with UTM Shared Network.")
        return
      }
      ip = String(addr)
      let secret = Data((0..<32).map { _ in UInt8.random(in: 0...255) })
      _ = try guest(["file", "push", vm, directory + "session"], secret)
      let p = NWParameters.tcp
      p.requiredLocalEndpoint = .hostPort(host: "192.168.64.1", port: 45765)
      let l = try NWListener(using: p)
      listener = l
      l.stateUpdateHandler = { [weak self] state in
        guard let self, self.active else { return }
        if case .failed(let err) = state { self.end(err.localizedDescription) }
        if case .ready = state {
          self.change("Connecting to Windows…", true)
          let machine = self.vm
          DispatchQueue.global().async { [weak self] in
            do { _ = try guest(["exec", machine, "--cmd", directory + "Receiver.exe"]) } catch {
              self?.q.async { [weak self] in
                if self?.peer == nil { self?.end("Windows receiver unavailable. Try again.") }
              }
            }
          }
        }
      }
      l.newConnectionHandler = { [weak self] c in
        guard let self, self.active, self.peer == nil, case .hostPort(let host, _) = c.endpoint,
          host.debugDescription.split(separator: "%").first.map(String.init) == self.ip
        else {
          c.cancel()
          return
        }
        c.start(queue: self.q)
        self.q.asyncAfter(deadline: .now() + 4) { [weak self] in if self?.peer !== c { c.cancel() }
        }
        c.receive(minimumIncompleteLength: 32, maximumLength: 32) { [weak self] bytes, _, _, _ in
          guard let self, self.active, self.peer == nil, bytes == secret else {
            c.cancel()
            return
          }
          self.peer = c
          self.listener?.cancel()
          self.listener = nil
          c.receive(minimumIncompleteLength: 1, maximumLength: 1) { [weak self] _, _, _, _ in
            self?.end("Windows disconnected. Camera off.")
          }
          self.startCapture()
        }
      }
      l.start(queue: q)
      q.asyncAfter(deadline: .now() + 20) { [weak self] in
        if self?.latest == 0 { self?.end("No video. Check Windows and try again.") }
      }
    } catch { end(error.localizedDescription) }
  }
  func startCapture() {
    guard
      let d = AVCaptureDevice.default(.builtInWideAngleCamera, for: .video, position: .unspecified),
      let i = try? AVCaptureDeviceInput(device: d)
    else {
      end("MacBook camera unavailable.")
      return
    }
    let s = AVCaptureSession()
    let o = AVCaptureVideoDataOutput()
    guard s.canAddInput(i) else {
      end("Camera is busy.")
      return
    }
    s.addInput(i)
    guard s.canSetSessionPreset(.hd1280x720) else {
      end("720p unavailable.")
      return
    }
    s.sessionPreset = .hd1280x720
    o.alwaysDiscardsLateVideoFrames = true
    o.videoSettings = [
      kCVPixelBufferPixelFormatTypeKey as String: kCVPixelFormatType_420YpCbCr8BiPlanarVideoRange
    ]
    o.setSampleBufferDelegate(self, queue: q)
    guard s.canAddOutput(o) else {
      end("Video unavailable.")
      return
    }
    s.addOutput(o)
    capture = s
    s.startRunning()
  }
  func captureOutput(
    _ output: AVCaptureOutput, didOutput sampleBuffer: CMSampleBuffer,
    from connection: AVCaptureConnection
  ) {
    let now = ProcessInfo.processInfo.systemUptime
    guard active, !waiting, now - latest > 0.041, let peer,
      let src = CMSampleBufferGetImageBuffer(sampleBuffer)
    else { return }
    var b = src
    if CVPixelBufferGetWidth(src) != 1280 || CVPixelBufferGetHeight(src) != 720
      || CVPixelBufferGetPlaneCount(src) != 2
    {
      if scaler == nil {
        VTPixelTransferSessionCreate(allocator: nil, pixelTransferSessionOut: &scaler)
      }
      if target == nil {
        CVPixelBufferCreate(
          nil, 1280, 720, kCVPixelFormatType_420YpCbCr8BiPlanarVideoRange,
          [kCVPixelBufferIOSurfacePropertiesKey: [:] as NSDictionary] as CFDictionary, &target)
      }
      guard let scaler, let target,
        VTPixelTransferSessionTransferImage(scaler, from: src, to: target) == noErr
      else {
        end("Video conversion failed")
        return
      }
      b = target
    }
    CVPixelBufferLockBaseAddress(b, .readOnly)
    defer { CVPixelBufferUnlockBaseAddress(b, .readOnly) }
    var frame = Data(capacity: 1_382_400)
    for i in 0...1 {
      guard let ptr = CVPixelBufferGetBaseAddressOfPlane(b, i)?.assumingMemoryBound(to: UInt8.self)
      else { return }
      let stride = CVPixelBufferGetBytesPerRowOfPlane(b, i)
      let rows = 720 >> i
      if stride == 1280 {
        frame.append(ptr, count: 1280 * rows)
      } else {
        for row in 0..<rows { frame.append(ptr + stride * row, count: 1280) }
      }
    }
    if latest == 0 {
      change("Sharing with Windows · 720p", true)
    }
    latest = now
    waiting = true
    peer.send(
      content: frame,
      completion: .contentProcessed { [weak self] e in
        self?.waiting = false
        if e != nil { self?.end("Camera off") }
      })
  }
  func stop() { q.async { self.end("Camera off") } }
  func end(_ msg: String) {
    guard active else { return }
    active = false
    listener?.cancel()
    peer?.cancel()
    capture?.stopRunning()
    capture = nil
    peer = nil
    listener = nil
    change(msg, false)
  }
}
typealias LocalState<T> = SwiftUI.State<T>
struct Panel: View {
  @AppStorage("guestName") var guestName = "Windows"
  @LocalState var link: Link?
  @LocalState var message = "Camera off"
  func toggle() {
    if let link {
      link.stop()
      return
    }
    let b = Link(vm: guestName.trimmingCharacters(in: .whitespacesAndNewlines))
    link = b
    message = "Checking camera permission…"
    b.change = { [weak b] msg, on in
      DispatchQueue.main.async {
        if link === b {
          message = msg
          if !on { link = nil }
        }
      }
    }
    b.begin()
  }
  var body: some View {
    VStack(spacing: 16) {
      Image(nsImage: NSApp.applicationIconImage).resizable().frame(width: 76, height: 76)
      Text("UTM Camera").font(.title.bold())
      TextField("UTM VM name or UUID", text: $guestName).textFieldStyle(.roundedBorder).disabled(
        link != nil
      ).accessibilityLabel("UTM VM name or UUID")
      Text(message).multilineTextAlignment(.center).lineLimit(4).textSelection(.enabled)
      Button(link == nil ? "Start Sharing" : "Stop Sharing") { toggle() }.disabled(
        guestName.trimmingCharacters(in: .whitespacesAndNewlines).isEmpty
          || guestName.hasPrefix("-")
      ).keyboardShortcut(.defaultAction).controlSize(.large).buttonStyle(.borderedProminent).tint(
        link == nil ? Color.blue : Color.red)
      Text("Open Camera in Windows and select MacBook Camera. Closing this window stops sharing.")
        .font(.callout).multilineTextAlignment(.center).foregroundStyle(.secondary)
    }.padding(26).frame(width: 380, height: 410).onDisappear { link?.stop() }
  }
}
@main struct CameraApp: App {
  var body: some Scene {
    Window("UTM Camera", id: "main") { Panel() }.windowResizability(.contentSize)
  }
}
