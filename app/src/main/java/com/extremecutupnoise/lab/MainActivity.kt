package com.extremecutupnoise.lab

import android.os.Bundle
import android.view.WindowManager
import androidx.activity.ComponentActivity
import androidx.activity.compose.setContent
import androidx.compose.foundation.background
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.ui.Modifier
import androidx.core.view.WindowCompat
import com.extremecutupnoise.lab.audio.AudioController
import com.extremecutupnoise.lab.ui.Ecunl
import com.extremecutupnoise.lab.ui.EcunlTheme
import com.extremecutupnoise.lab.ui.RackScreen

class MainActivity : ComponentActivity() {

    private lateinit var controller: AudioController

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        WindowCompat.setDecorFitsSystemWindows(window, false)
        window.addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON)

        controller = AudioController(this)

        setContent {
            EcunlTheme {
                androidx.compose.foundation.layout.Box(
                    Modifier
                        .fillMaxSize()
                        .background(Ecunl.Ink),
                ) {
                    RackScreen(controller)
                }
            }
        }
    }

    override fun onPause() {
        controller.suspendForBackground()
        super.onPause()
    }

    override fun onResume() {
        super.onResume()
        controller.resumeAfterBackground()
    }

    override fun onDestroy() {
        controller.close()
        super.onDestroy()
    }
}
