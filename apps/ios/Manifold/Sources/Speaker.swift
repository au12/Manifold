import AVFoundation

/// Plays the simulation. The sound path changes when headphones are plugged in or a call begins, so it is built again
/// when that happens. Where there is no loudspeaker at all the engine keeps turning in silence.
final class Speaker {
    enum State: Int { case off, playing, silent }
    private(set) var state = State.off, rate = 0.0, wait = 0.0, reopened = 0, lastError = ""
    /// Another app took the sound, or the headphones came out.
    var onPause: (String) -> Void = { _ in }, onResume: () -> Void = {}
    /// Whether the sound comes out of the phone itself, not out of headphones, a car or another speaker.
    private(set) var own = true
    var onRoute: () -> Void = {}
    private let app: OpaquePointer; private var engine: AVAudioEngine?, silence: DispatchSourceTimer?, wanted = false
    private let count = UnsafeMutablePointer<UInt32>.allocate(capacity: 1)
    var made: UInt32 { count.pointee }

    init(_ app: OpaquePointer) {
        self.app = app; count.pointee = 0; let c = NotificationCenter.default
        c.addObserver(forName: AVAudioSession.interruptionNotification, object: nil, queue: .main) { [weak self] n in
            guard let self, let raw = n.userInfo?[AVAudioSessionInterruptionTypeKey] as? UInt else { return }
            if raw == AVAudioSession.InterruptionType.began.rawValue { if self.wanted { self.onPause("another app") } } else if (n.userInfo?[AVAudioSessionInterruptionOptionKey] as? UInt ?? 0) & AVAudioSession.InterruptionOptions.shouldResume.rawValue != 0 { self.onResume() }
        }
        c.addObserver(forName: AVAudioSession.routeChangeNotification, object: nil, queue: .main) { [weak self] n in if n.userInfo?[AVAudioSessionRouteChangeReasonKey] as? UInt == AVAudioSession.RouteChangeReason.oldDeviceUnavailable.rawValue, self?.wanted == true { self?.onPause("headphones out") }; self?.look() }
        c.addObserver(forName: .AVAudioEngineConfigurationChange, object: nil, queue: .main) { [weak self] _ in self?.again("the sound path changed") }
        c.addObserver(forName: AVAudioSession.mediaServicesWereResetNotification, object: nil, queue: .main) { [weak self] _ in self?.again("the sound service restarted") }
    }
    func start() { guard !wanted else { return }; wanted = true; open() }
    func stop() { wanted = false; close(); state = .off; try? AVAudioSession.sharedInstance().setActive(false, options: .notifyOthersOnDeactivation) }

    private func look() { let to = AVAudioSession.sharedInstance().currentRoute.outputs, mine = to.isEmpty || to.allSatisfy { $0.portType == .builtInSpeaker || $0.portType == .builtInReceiver }; if mine != own { own = mine; Trace.log("sound", mine ? "through the phone's own speaker" : "through headphones or another speaker"); onRoute() } }
    private func again(_ why: String) { guard wanted else { return }; reopened += 1; Trace.log("sound", why); close(); open() }
    private func close() { engine?.stop(); engine = nil; silence?.cancel(); silence = nil }
    private func open() {
        do {
            let s = AVAudioSession.sharedInstance(); try s.setCategory(.playback, mode: .default); try? s.setPreferredSampleRate(48000); try? s.setPreferredIOBufferDuration(0.006); try s.setActive(true); look()
            guard s.outputNumberOfChannels > 0, let format = AVAudioFormat(commonFormat: .pcmFormatFloat32, sampleRate: 48000, channels: 2, interleaved: true) else { throw CocoaError(.featureUnsupported) }
            let app = app, count = count
            let source = AVAudioSourceNode(format: format) { _, _, frames, list in if let to = list.pointee.mBuffers.mData { mf_audio(app, to.assumingMemoryBound(to: Float.self), Int32(frames)) }; count.pointee &+= frames; return noErr }
            let e = AVAudioEngine(); e.attach(source); e.connect(source, to: e.mainMixerNode, format: AVAudioFormat(standardFormatWithSampleRate: 48000, channels: 2)); e.prepare(); try e.start()
            engine = e; state = .playing; rate = s.sampleRate; wait = s.outputLatency + s.ioBufferDuration; Trace.log("sound", "playing at \(Int(rate)) Hz, \(Int(wait * 1000)) ms ahead"); watch()
        } catch { lastError = error.localizedDescription; Trace.trouble("sound", "no loudspeaker: \(lastError)"); quiet() }
    }
    /// If the system took the sound path but never asks for sound, go on in silence.
    private func watch() { let was = made, e = engine; DispatchQueue.main.asyncAfter(deadline: .now() + 1.5) { [weak self] in guard let self, self.wanted, self.engine === e, e != nil, self.made == was else { return }; self.lastError = "the system never asked for sound"; Trace.trouble("sound", self.lastError); self.close(); self.quiet() } }
    private func quiet() {
        state = .silent; let app = app, count = count, room = UnsafeMutablePointer<Float>.allocate(capacity: 960); var due = DispatchTime.now().uptimeNanoseconds
        let t = DispatchSource.makeTimerSource(queue: DispatchQueue(label: "silence", qos: .userInteractive)); t.schedule(deadline: .now(), repeating: .milliseconds(10))
        t.setEventHandler { let now = DispatchTime.now().uptimeNanoseconds; if now > due + 200_000_000 { due = now }; while due <= now { mf_audio(app, room, 480); count.pointee &+= 480; due += 10_000_000 } }
        t.setCancelHandler { room.deallocate() }; silence = t; t.resume()
    }
}
