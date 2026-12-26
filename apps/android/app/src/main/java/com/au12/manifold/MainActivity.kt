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
import android.view.Choreographer
import android.view.KeyEvent
import android.view.WindowManager
import androidx.activity.ComponentActivity
import androidx.activity.SystemBarStyle
import androidx.activity.compose.BackHandler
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
import androidx.compose.ui.layout.onSizeChanged
import androidx.compose.ui.platform.LocalDensity
import androidx.compose.ui.semantics.LiveRegionMode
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
    /** Another app took the sound, or the headphones came out. The engine waits, frozen, until you tap. */
    private var paused by mutableStateOf(false); private var visible = false
    private val focus by lazy { AudioFocusRequest.Builder(AudioManager.AUDIOFOCUS_GAIN).setAudioAttributes(AudioAttributes.Builder().setUsage(AudioAttributes.USAGE_GAME).setContentType(AudioAttributes.CONTENT_TYPE_MUSIC).build())
        .setOnAudioFocusChangeListener { if (it == AudioManager.AUDIOFOCUS_LOSS || it == AudioManager.AUDIOFOCUS_LOSS_TRANSIENT) pause("another app") else if (it == AudioManager.AUDIOFOCUS_GAIN) resume() }.build() }
    private val unplugged = object : BroadcastReceiver() { override fun onReceive(c: Context, i: Intent) = pause("headphones out") }

    /** The phone's own speaker plays when nothing else that can is connected. Told once at the start, and whenever something is plugged in or out. */
    private val outputs = object : AudioDeviceCallback() {
        override fun onAudioDevicesAdded(d: Array<out AudioDeviceInfo>) = look(); override fun onAudioDevicesRemoved(d: Array<out AudioDeviceInfo>) = look()
        fun look() { machine.ownSpeaker = getSystemService(AudioManager::class.java).getDevices(AudioManager.GET_DEVICES_OUTPUTS).none { it.type in ELSEWHERE } }
    }

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        enableEdgeToEdge(SystemBarStyle.dark(0), SystemBarStyle.dark(0)); volumeControlStream = AudioManager.STREAM_MUSIC; window.addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON)
        machine = machine(this); val m = machine
        setContent { ManifoldTheme { App(m, paused, ::resume, ::share) { AndroidView({ c -> EngineView(c).also { screen = it } }, Modifier.fillMaxSize(), onRelease = { screen = null }) } } }
    }
    override fun onStart() { super.onStart(); visible = true; Trace.log("app") { "shown" }; registerReceiver(unplugged, IntentFilter(AudioManager.ACTION_AUDIO_BECOMING_NOISY), RECEIVER_NOT_EXPORTED); getSystemService(AudioManager::class.java).requestAudioFocus(focus); getSystemService(AudioManager::class.java).registerAudioDeviceCallback(outputs, null); if (!paused) Core.speaker(true); lean(true) }
    override fun onStop() {
        super.onStop(); visible = false; Trace.log("app") { "hidden" }; unregisterReceiver(unplugged); getSystemService(AudioManager::class.java).unregisterAudioDeviceCallback(outputs); lean(false); machine.pedals(0.0, 0.0); if (machine.recording) machine.record(); Core.speaker(false); getSystemService(AudioManager::class.java).abandonAudioFocusRequest(focus); Trace.flush()
    }
    override fun onResume() { super.onResume(); screen?.onResume() }
    override fun onPause() { super.onPause(); screen?.onPause() }
    private fun pause(why: String) { if (paused || !visible) return; Trace.log("sound") { "paused: $why" }; paused = true; machine.pedals(0.0, 0.0); Core.speaker(false) }
    private fun resume() { if (!paused) return; paused = false; getSystemService(AudioManager::class.java).requestAudioFocus(focus); if (visible) Core.speaker(true) }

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
    private fun lean(on: Boolean) { val s = getSystemService(SensorManager::class.java); if (!on) { s.unregisterListener(leaning); from = null } else s.getDefaultSensor(Sensor.TYPE_GAME_ROTATION_VECTOR)?.let { s.registerListener(leaning, it, SensorManager.SENSOR_DELAY_GAME) } }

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
        val m = machine; if (m.page != Page.DRIVE) return false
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
            AudioDeviceInfo.TYPE_USB_HEADSET, AudioDeviceInfo.TYPE_USB_DEVICE, AudioDeviceInfo.TYPE_USB_ACCESSORY, AudioDeviceInfo.TYPE_DOCK, AudioDeviceInfo.TYPE_REMOTE_SUBMIX, AudioDeviceInfo.TYPE_HDMI, AudioDeviceInfo.TYPE_HDMI_ARC, AudioDeviceInfo.TYPE_HDMI_EARC, AudioDeviceInfo.TYPE_HEARING_AID, AudioDeviceInfo.TYPE_AUX_LINE, AudioDeviceInfo.TYPE_BUS, 30, 31)      // the last two, a Bluetooth broadcast and an analogue dock, have no name yet in Android 12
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
    LaunchedEffect(Unit) { while (!still) m.frame(withFrameNanos { it } / 1e9) }
    val room = stage.room(m.panel, size, density); LaunchedEffect(room) { if (size != IntSize.Zero) Core.layout(room[0], room[1], density.toDouble(), room[2], room[3], room[4], room[5]) }
    Box(Modifier.fillMaxSize().background(C.floor).onSizeChanged { size = it }) {
        picture()
        Box(Modifier.fillMaxSize().turnable())
        BackHandler(m.page != Page.DRIVE || m.panel != Panel.NONE) { when { m.page == Page.QUIZ -> m.quizLeave(m.asked == 0); m.page == Page.TOUR -> if (m.tour > 0) m.tour(m.tour - 1) else m.leaveTour(); m.page != Page.DRIVE -> m.page = Page.DRIVE; else -> m.open(m.panel) } }
        if (m.page == Page.DRIVE) DriveScreen(m, stage, onShare)
        if (m.page == Page.QUIZ) QuizScreen(m, stage)
        AnimatedVisibility(m.page == Page.GARAGE, enter = fadeIn(), exit = fadeOut()) { GarageScreen(m) }
        AnimatedVisibility(m.page == Page.SETTINGS, enter = fadeIn(), exit = fadeOut()) { SettingsScreen(m, onShare) }
        AnimatedVisibility(m.page == Page.TOUR, enter = fadeIn(), exit = fadeOut()) { TourScreen(m) }
        if (paused) Column(Modifier.fillMaxSize().background(C.floor.copy(alpha = 0.88f)).padding(32.dp), Arrangement.Center, Alignment.CenterHorizontally) { Text("Paused", style = T.title); Text("Another app took the sound, or your headphones came out.", Modifier.padding(top = 6.dp, bottom = 20.dp), style = T.body); Plain("Go on", onResume, on = true, icon = Icons.Outlined.PlayArrow) }
        m.toast?.let { t -> LaunchedEffect(t) { delay(2200); m.toast = null }; Text(t, Modifier.align(Alignment.TopCenter).windowInsetsPadding(WindowInsets.safeDrawing).padding(top = 70.dp).clip(Round).background(C.chalk).padding(18.dp, 11.dp).semantics { liveRegion = LiveRegionMode.Polite }, style = T.item, color = C.floor) }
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
