package com.au12.manifold

import android.annotation.SuppressLint
import android.content.BroadcastReceiver
import android.content.Context
import android.content.Intent
import android.content.IntentFilter
import android.hardware.Sensor
import android.hardware.SensorEvent
import android.hardware.SensorEventListener
import android.hardware.SensorManager
import android.media.AudioAttributes
import android.media.AudioDeviceCallback
import android.media.AudioDeviceInfo
import android.media.AudioFocusRequest
import android.media.AudioManager
import android.opengl.GLSurfaceView
import android.os.Bundle
import android.os.Handler
import android.os.HandlerThread
import android.os.Process
import android.os.VibratorManager
import android.provider.Settings
import android.view.Choreographer
import android.view.KeyEvent
import androidx.activity.ComponentActivity
import androidx.activity.SystemBarStyle
import androidx.activity.compose.BackHandler
import androidx.activity.compose.LocalActivity
import androidx.activity.compose.setContent
import androidx.activity.enableEdgeToEdge
import androidx.compose.animation.AnimatedVisibility
import androidx.compose.animation.fadeIn
import androidx.compose.animation.fadeOut
import androidx.compose.foundation.background
import androidx.compose.foundation.layout.*
import androidx.compose.material.icons.Icons
import androidx.compose.material.icons.outlined.PlayArrow
import androidx.compose.material3.Text
import androidx.compose.runtime.*
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.input.pointer.pointerInput
import androidx.compose.ui.layout.onSizeChanged
import androidx.compose.ui.platform.LocalDensity
import androidx.compose.ui.platform.LocalView
import androidx.compose.ui.semantics.LiveRegionMode
import androidx.compose.ui.semantics.clearAndSetSemantics
import androidx.compose.ui.semantics.liveRegion
import androidx.compose.ui.semantics.semantics
import androidx.compose.ui.unit.IntSize
import androidx.compose.ui.unit.dp
import androidx.compose.ui.viewinterop.AndroidView
import androidx.core.content.FileProvider
import com.au12.manifold.ui.*
import kotlinx.coroutines.delay
import java.io.File
import javax.microedition.khronos.egl.EGLConfig
import javax.microedition.khronos.opengles.GL10

class MainActivity : ComponentActivity() {
    lateinit var machine: Machine; private set
    private var screen: EngineView? = null
    private var visible = false
    private val focus by lazy { AudioFocusRequest.Builder(AudioManager.AUDIOFOCUS_GAIN).setAudioAttributes(AudioAttributes.Builder().setUsage(AudioAttributes.USAGE_GAME).setContentType(AudioAttributes.CONTENT_TYPE_MUSIC).build())
        .setOnAudioFocusChangeListener { if (it == AudioManager.AUDIOFOCUS_LOSS) pause("another app") else if (it == AudioManager.AUDIOFOCUS_LOSS_TRANSIENT) pause("another app, for a moment", true) else if (it == AudioManager.AUDIOFOCUS_GAIN && machine.borrowed) resume() }.build() }
    private val unplugged = object : BroadcastReceiver() { override fun onReceive(c: Context, i: Intent) = pause("headphones out") }

    /** The phone's own speaker plays when nothing else that can is connected. Told once at the start, and whenever something is plugged in or out. */
    private val outputs = object : AudioDeviceCallback() {
        override fun onAudioDevicesAdded(d: Array<out AudioDeviceInfo>) = look(); override fun onAudioDevicesRemoved(d: Array<out AudioDeviceInfo>) = look()
        fun look() { machine.ownSpeaker = getSystemService(AudioManager::class.java).getDevices(AudioManager.GET_DEVICES_OUTPUTS).none { it.type in ELSEWHERE } }
    }

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        enableEdgeToEdge(SystemBarStyle.dark(0), SystemBarStyle.dark(0)); volumeControlStream = AudioManager.STREAM_MUSIC
        machine = machine(this); val m = machine
        setContent {
            LaunchedEffect(m.on) { if (m.on && visible && !m.paused && !ask()) pause("another app has the sound") }
            val tilt = m.settings.let { m.store.tilt }; LaunchedEffect(tilt) { lean(visible) }
            ManifoldTheme { App(m, m.paused, ::resume, ::share) { AndroidView({ c -> EngineView(c).also { screen = it } }, Modifier.fillMaxSize(), onRelease = { screen = null }) } }
        }
    }
    override fun onStart() { super.onStart(); visible = true; machine.setting { still = Settings.Global.getFloat(contentResolver, Settings.Global.ANIMATOR_DURATION_SCALE, 1f) == 0f }; Trace.log("app") { "shown" }; registerReceiver(unplugged, IntentFilter(AudioManager.ACTION_AUDIO_BECOMING_NOISY), RECEIVER_NOT_EXPORTED); getSystemService(AudioManager::class.java).registerAudioDeviceCallback(outputs, null); if (machine.on && !machine.paused && !ask()) pause("another app has the sound"); if (!machine.paused) Core.speaker(true); lean(true) }
    override fun onStop() {
        super.onStop(); visible = false; Trace.log("app") { "hidden" }; unregisterReceiver(unplugged); getSystemService(AudioManager::class.java).unregisterAudioDeviceCallback(outputs); lean(false); lift(); if (machine.recording) machine.kept = machine.record(); Core.speaker(false); getSystemService(AudioManager::class.java).abandonAudioFocusRequest(focus); Trace.flush()
    }
    override fun onResume() { super.onResume(); screen?.onResume() }
    override fun onPause() { super.onPause(); screen?.onPause() }
    /** The sound is asked for once the engine runs, so looking at the app doesn't stop your music. During a call the answer is no. */
    private fun ask() = getSystemService(AudioManager::class.java).requestAudioFocus(focus) == AudioManager.AUDIOFOCUS_REQUEST_GRANTED
    /** What lasts, such as headphones that came out, counts for more than a call: when that is over, the engine doesn't go on aloud. */
    private fun pause(why: String, borrowed: Boolean = false) {
        if (!visible) return; val m = machine; m.borrowed = borrowed && (m.borrowed || !m.paused); if (m.paused) return
        Trace.log("sound") { "paused: $why" }; m.paused = true; lift(); Core.speaker(false)
    }
    private fun resume() { val m = machine; if (!m.paused) return; if (m.on && !ask()) { m.say("Another app still has the sound"); return }; m.paused = false; m.borrowed = false; if (visible) Core.speaker(true) }
    /** Both feet off, those on a keyboard too. */
    private fun lift() { gasKey = 0.0; brakeKey = 0.0; machine.pedals(0.0, 0.0) }

    /** The engine turns a little as the hand does. What it leans from follows slowly, so any way of holding the phone is level. */
    private var from: FloatArray? = null
    private val leaning = object : SensorEventListener {
        private val r = FloatArray(9); private val o = FloatArray(3)
        override fun onSensorChanged(e: SensorEvent) {
            if (!machine.store.tilt) return
            SensorManager.getRotationMatrixFromVector(r, e.values); SensorManager.getOrientation(r, o); val was = from ?: o.copyOf().also { from = it }
            fun off(i: Int): Double { var d = (o[i] - was[i]).toDouble(); while (d > Math.PI) d -= 2 * Math.PI; while (d < -Math.PI) d += 2 * Math.PI; was[i] += (d * 0.012).toFloat(); return d }
            Core.tilt((off(2) * 0.35).coerceIn(-0.22, 0.22), (off(1) * 0.25).coerceIn(-0.12, 0.12))
        }
        override fun onAccuracyChanged(s: Sensor?, a: Int) {}
    }
    private fun lean(on: Boolean) { val s = getSystemService(SensorManager::class.java); if (!on || !machine.store.tilt) { s.unregisterListener(leaning); from = null } else s.getDefaultSensor(Sensor.TYPE_GAME_ROTATION_VECTOR)?.let { s.registerListener(leaning, it, SensorManager.SENSOR_DELAY_GAME) } }

    private fun share(f: File) {
        val type = if (f.extension == "wav") "audio/wav" else "application/zip"; val uri = FileProvider.getUriForFile(this, "$packageName.files", f)
        startActivity(Intent.createChooser(Intent(Intent.ACTION_SEND).setType(type).putExtra(Intent.EXTRA_STREAM, uri).addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION).apply { clipData = android.content.ClipData.newRawUri(f.name, uri) }, f.name))
    }

    /** A keyboard works too: W and S or the arrows for the pedals, Q and E to shift, Enter for the ignition. */
    @SuppressLint("GestureBackNavigation")
    override fun onKeyDown(code: Int, e: KeyEvent): Boolean = key(code, true, e.repeatCount) || super.onKeyDown(code, e)
    override fun onKeyUp(code: Int, e: KeyEvent): Boolean = key(code, false, 0) || super.onKeyUp(code, e)
    private var gasKey = 0.0; private var brakeKey = 0.0
    private fun key(code: Int, down: Boolean, again: Int): Boolean {
        val m = machine; if (down && m.page == Page.TOUR) m.keyed = true; if (down && (m.page != Page.DRIVE || m.paused)) return false      // letting go counts everywhere
        when (code) {
            KeyEvent.KEYCODE_W, KeyEvent.KEYCODE_DPAD_UP, KeyEvent.KEYCODE_BUTTON_R2 -> { gasKey = if (down) 1.0 else 0.0; if (again == 0) m.pedals(gasKey, brakeKey) }
            KeyEvent.KEYCODE_S, KeyEvent.KEYCODE_DPAD_DOWN, KeyEvent.KEYCODE_BUTTON_L2 -> { brakeKey = if (down) 1.0 else 0.0; if (again == 0) m.pedals(gasKey, brakeKey) }
            KeyEvent.KEYCODE_E, KeyEvent.KEYCODE_BUTTON_R1 -> if (down && again == 0) m.shift(1); KeyEvent.KEYCODE_Q, KeyEvent.KEYCODE_BUTTON_L1 -> if (down && again == 0) m.shift(-1); KeyEvent.KEYCODE_ENTER, KeyEvent.KEYCODE_BUTTON_START -> if (down && again == 0) m.ignition()
            else -> return false
        }
        return true
    }

    companion object {
        private val ELSEWHERE = setOf(AudioDeviceInfo.TYPE_WIRED_HEADSET, AudioDeviceInfo.TYPE_WIRED_HEADPHONES, AudioDeviceInfo.TYPE_LINE_ANALOG, AudioDeviceInfo.TYPE_LINE_DIGITAL, AudioDeviceInfo.TYPE_BLUETOOTH_A2DP, AudioDeviceInfo.TYPE_BLE_HEADSET, AudioDeviceInfo.TYPE_BLE_SPEAKER,
            AudioDeviceInfo.TYPE_USB_HEADSET, AudioDeviceInfo.TYPE_USB_DEVICE, AudioDeviceInfo.TYPE_USB_ACCESSORY, AudioDeviceInfo.TYPE_DOCK, AudioDeviceInfo.TYPE_REMOTE_SUBMIX, AudioDeviceInfo.TYPE_HDMI, AudioDeviceInfo.TYPE_HDMI_ARC, AudioDeviceInfo.TYPE_HDMI_EARC, AudioDeviceInfo.TYPE_HEARING_AID, AudioDeviceInfo.TYPE_AUX_LINE, AudioDeviceInfo.TYPE_BUS, 30, 31)      // the last two, a Bluetooth broadcast and an analog dock, have no name yet in Android 12
        /** One for the life of the process: turning the phone or coming back to the app doesn't stop the engine. */
        private var made: Machine? = null
        fun machine(c: Context): Machine = made ?: run {
            val a = c.applicationContext; Crash.watch(a); val store = Store(a.getSharedPreferences("manifold", Context.MODE_PRIVATE)); Trace.open(File(a.filesDir, "record"), store.debugUntil > System.currentTimeMillis())
            Machine(Garage(a.assets.open("phone.json").bufferedReader().use { it.readText() }), store, a.cacheDir, Buzz(a.getSystemService(VibratorManager::class.java)?.defaultVibrator)).also { made = it; if (!store.toured) it.openTour() }
        }
    }
}

@Composable fun App(m: Machine, paused: Boolean, onResume: () -> Unit, onShare: (File) -> Unit, picture: @Composable () -> Unit) {
    val stage = remember { Stage() }; var size by remember { mutableStateOf(IntSize.Zero) }; val density = LocalDensity.current.density
    val still = androidx.compose.ui.platform.LocalInspectionMode.current // a test turns the clock itself
    // The instruments move sixty times a second, or as often as the display does if that is less than twice as much. More nobody sees, and it costs battery.
    LaunchedEffect(Unit) { var last = 0L; while (!still) { val at = withFrameNanos { it }; if (at - last > 9_500_000) { last = at; m.frame(at / 1e9) } } }
    val room = if (m.page == Page.TOUR) stage.walk(size, density) else stage.room(m.panel, size, density); LaunchedEffect(room) { if (size != IntSize.Zero && room[4] > 0) Core.layout(room[0], room[1], density.toDouble(), room[2], room[3], room[4], room[5]) }
    // What you recorded before you left is offered once you are back.
    LaunchedEffect(m.kept, m.page) { m.kept?.let { if (m.page != Page.TOUR) { m.kept = null; onShare(it) } } }
    val view = LocalView.current; val lit = !paused && (m.on || m.recording || m.page == Page.TOUR); DisposableEffect(lit) { view.keepScreenOn = lit; onDispose { view.keepScreenOn = false } }
    Box(Modifier.fillMaxSize().background(C.floor).onSizeChanged { size = it }) {
        Box(if (paused) Modifier.fillMaxSize().clearAndSetSemantics { } else Modifier.fillMaxSize()) {
            picture()
            Box(Modifier.fillMaxSize().turnable())
            BackHandler(m.page != Page.DRIVE || m.panel != Panel.NONE) { when { m.page == Page.QUIZ -> m.quizLeave(m.asked == 0); m.page == Page.TOUR -> m.backward(); m.page != Page.DRIVE -> m.page = Page.DRIVE; else -> m.open(m.panel) } }
            if (m.page == Page.DRIVE) DriveScreen(m, stage, onShare)
            if (m.page == Page.QUIZ) QuizScreen(m, stage)
            AnimatedVisibility(m.page == Page.GARAGE, enter = fadeIn(), exit = fadeOut()) { GarageScreen(m) }
            AnimatedVisibility(m.page == Page.SETTINGS, enter = fadeIn(), exit = fadeOut()) { SettingsScreen(m, onShare) }
            AnimatedVisibility(m.page == Page.TOUR, enter = fadeIn(), exit = fadeOut()) { TourScreen(m, stage) }
        }
        if (paused) {
            val activity = LocalActivity.current; BackHandler { activity?.moveTaskToBack(true) }      // made only now, so it comes before the one in Settings
            // The cover only listens. That is enough to keep a touch from what is below, and if it took them, a finger that shakes could never press Go on.
            Column(Modifier.fillMaxSize().background(C.floor.copy(alpha = 0.88f)).pointerInput(Unit) { awaitPointerEventScope { while (true) awaitPointerEvent() } }.padding(32.dp), Arrangement.Center, Alignment.CenterHorizontally) { Text("Paused", style = T.title); Text("Another app took the sound, or your headphones came out.", Modifier.padding(top = 6.dp, bottom = 20.dp), style = T.body); Plain("Go on", onResume, on = true, icon = Icons.Outlined.PlayArrow) }
        }
        m.toast?.let { t -> LaunchedEffect(t) { delay(2200); m.toast = null }; Text(t, Modifier.align(Alignment.TopCenter).windowInsetsPadding(WindowInsets.safeDrawing).padding(top = 70.dp).padding(horizontal = 16.dp).clip(Round).background(C.chalk).padding(18.dp, 11.dp).semantics { liveRegion = LiveRegionMode.Polite }, style = T.item, color = C.floor) }
    }
}

/** Where the engine is drawn. It has a thread of its own, so a busy screen never holds up the buttons. A second one only listens to the display:
 * it asks for each picture as the display starts one, and the engine is moved on by that clock. */
@SuppressLint("ViewConstructor")
class EngineView(c: Context) : GLSurfaceView(c), GLSurfaceView.Renderer, Choreographer.FrameCallback {
    private var w = 0; private var h = 0; @Volatile private var clock: HandlerThread? = null
    init { setEGLContextClientVersion(3); setEGLConfigChooser(8, 8, 8, 0, 0, 0); preserveEGLContextOnPause = true; setRenderer(this); renderMode = RENDERMODE_WHEN_DIRTY; importantForAccessibility = IMPORTANT_FOR_ACCESSIBILITY_NO }
    override fun onAttachedToWindow() { super.onAttachedToWindow(); listen(true) }
    override fun onDetachedFromWindow() { listen(false); super.onDetachedFromWindow() }
    override fun onResume() { super.onResume(); listen(isAttachedToWindow) }
    override fun onPause() { listen(false); super.onPause() }
    private fun listen(on: Boolean) {
        if (on == (clock != null)) return; if (!on) { clock?.quit(); clock = null; return }
        val t = HandlerThread("clock", Process.THREAD_PRIORITY_DISPLAY); clock = t; t.start(); Handler(t.looper).post { Choreographer.getInstance().postFrameCallback(this) }
    }
    override fun doFrame(nanos: Long) { if (Thread.currentThread() !== clock) return; Choreographer.getInstance().postFrameCallback(this); if (Core.beat(nanos)) requestRender() }
    override fun onSurfaceCreated(gl: GL10?, config: EGLConfig?) { val wrong = Core.pictureMake(); if (wrong.isEmpty()) Trace.log("picture") { Core.pictureName() } else Trace.trouble("picture", "could not be drawn: $wrong") }
    override fun onSurfaceChanged(gl: GL10?, width: Int, height: Int) { w = width; h = height; Trace.log("picture") { "$width by $height" } }
    override fun onDrawFrame(gl: GL10?) = Core.pictureDraw(w, h)
}
