import AVFoundation

/// Plays the simulation. The sound path changes when headphones are plugged in or a call begins, so it is built again
/// when that happens. Where there is no loudspeaker at all the engine keeps turning in silence.
final class Speaker {
    enum State: Int { case off, playing, silent }
    private(set) var state = State.off, rate = 0.0, wait = 0.0, reopened = 0, lastError = ""
    /// Another app took the sound, which may only be for a moment, or the headphones came out.
    var onPause: (String, Bool) -> Void = { _, _ in }, onResume: () -> Void = {}
    /// Whether the sound comes out of the phone itself, not out of headphones, a car or another speaker.
    private(set) var own = true
    var onRoute: () -> Void = {}
    private let app: OpaquePointer; private var engine: AVAudioEngine?, silence: DispatchSourceTimer?, wanted = false, tries = 0, path = 0
    private let still = DispatchQueue(label: "silence", qos: .userInteractive)
    private let count = UnsafeMutablePointer<UInt32>.allocate(capacity: 1)
    var made: UInt32 { count.pointee }

    init(_ app: OpaquePointer) {
        self.app = app; count.pointee = 0; let c = NotificationCenter.default
        c.addObserver(forName: AVAudioSession.interruptionNotification, object: nil, queue: .main) { [weak self] n in
            guard let self, let raw = n.userInfo?[AVAudioSessionInterruptionTypeKey] as? UInt else { return }
            if raw == AVAudioSession.InterruptionType.began.rawValue { if self.wanted { self.onPause("another app", true) } } else if (n.userInfo?[AVAudioSessionInterruptionOptionKey] as? UInt ?? 0) & AVAudioSession.InterruptionOptions.shouldResume.rawValue != 0 { self.onResume() }
        }
        c.addObserver(forName: AVAudioSession.routeChangeNotification, object: nil, queue: .main) { [weak self] n in if n.userInfo?[AVAudioSessionRouteChangeReasonKey] as? UInt == AVAudioSession.RouteChangeReason.oldDeviceUnavailable.rawValue { self?.onPause("headphones out", false) }; self?.look() }
        // The engine calls from a queue of its own and must not be taken down there, or the app hangs. So this only passes the news on.
        c.addObserver(forName: .AVAudioEngineConfigurationChange, object: nil, queue: nil) { [weak self] n in
            guard let from = n.object as? AVAudioEngine else { return }; let which = ObjectIdentifier(from)
            DispatchQueue.main.async { [weak self] in guard let self, let e = self.engine, ObjectIdentifier(e) == which else { return }; self.again("the sound path changed") }
        }
        c.addObserver(forName: AVAudioSession.mediaServicesWereResetNotification, object: nil, queue: .main) { [weak self] _ in self?.again("the sound service restarted") }
    }
    func start() { guard !wanted else { return }; wanted = true; tries = 0; open() }
    func stop() { wanted = false; close(); state = .off; try? AVAudioSession.sharedInstance().setActive(false, options: .notifyOthersOnDeactivation) }

    private func look() { let to = AVAudioSession.sharedInstance().currentRoute.outputs, mine = to.isEmpty || to.allSatisfy { $0.portType == .builtInSpeaker || $0.portType == .builtInReceiver }; if mine != own { own = mine; Trace.log("sound", mine ? "through the phone's own speaker" : "through headphones or another speaker"); onRoute() } }
    private func again(_ why: String) { guard wanted else { return }; reopened += 1; Trace.log("sound", why); close(); open() }
    /// The old engine is kept a moment longer: the news of the change holds on to it too, and if that is the last to let go, the system stops the app.
    private func close() {
        if let e = engine { e.stop(); engine = nil; DispatchQueue.main.asyncAfter(deadline: .now() + 2) { withExtendedLifetime(e) {} } }
        if let t = silence { t.cancel(); silence = nil; still.sync {} }      // two threads must never ask the simulation for sound at once
    }
    private func open() {
        path += 1
        do {
            let s = AVAudioSession.sharedInstance(); try s.setCategory(.playback, mode: .default); try? s.setPreferredSampleRate(48000); try? s.setPreferredIOBufferDuration(0.012); try s.setActive(true); look()
            guard s.outputNumberOfChannels > 0, let format = AVAudioFormat(commonFormat: .pcmFormatFloat32, sampleRate: 48000, channels: 2, interleaved: true) else { throw CocoaError(.featureUnsupported) }
            let app = app, count = count
            let source = AVAudioSourceNode(format: format) { _, _, frames, list in if let to = list.pointee.mBuffers.mData { mf_audio(app, to.assumingMemoryBound(to: Float.self), Int32(frames)) }; count.pointee &+= frames; return noErr }
            let e = AVAudioEngine(); e.attach(source); e.connect(source, to: e.mainMixerNode, format: AVAudioFormat(standardFormatWithSampleRate: 48000, channels: 2)); e.prepare(); engine = e; try e.start()
            state = .playing; rate = s.sampleRate; wait = s.outputLatency + s.ioBufferDuration; Trace.log("sound", "playing at \(Int(rate)) Hz, \(Int(wait * 1000)) ms ahead"); watch()
        } catch { close(); failed(error.localizedDescription) }
    }
    /// If the system took the sound path but never asks for sound, go on in silence.
    private func watch() {
        let was = made, mine = path
        DispatchQueue.main.asyncAfter(deadline: .now() + 1.5) { [weak self] in
            guard let self, self.wanted, self.state == .playing, self.path == mine else { return }
            if self.made != was { self.tries = 0 } else { self.close(); self.failed("the system never asked for sound") }
        }
    }
    private func failed(_ why: String) { if why != lastError { Trace.trouble("sound", "no loudspeaker: \(why)") }; lastError = why; quiet(); retry() }
    /// Another app may have the sound for now. Asks again after 5, 10, 20, 40 and then every 60 seconds.
    private func retry() {
        guard !Beat.gentle else { return }; let mine = path, after = min(60, 5 << min(tries, 4)); tries += 1
        DispatchQueue.main.asyncAfter(deadline: .now() + .seconds(after)) { [weak self] in guard let self, self.wanted, self.state == .silent, self.path == mine else { return }; self.close(); self.open() }
    }
    private func quiet() {
        state = .silent; let app = app, count = count, room = UnsafeMutablePointer<Float>.allocate(capacity: 960); var due = DispatchTime.now().uptimeNanoseconds
        let t = DispatchSource.makeTimerSource(queue: still); t.schedule(deadline: .now(), repeating: .milliseconds(10))
        t.setEventHandler { let now = DispatchTime.now().uptimeNanoseconds; if now > due + 200_000_000 { due = now }; while due <= now { mf_audio(app, room, 480); count.pointee &+= 480; due += 10_000_000 } }
        t.setCancelHandler { room.deallocate() }; silence = t; t.resume()
    }
}
