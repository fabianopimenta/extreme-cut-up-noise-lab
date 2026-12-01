package com.extremecutupnoise.lab

import android.Manifest
import android.content.pm.PackageManager
import android.os.Build
import android.os.Bundle
import android.view.WindowManager
import androidx.activity.ComponentActivity
import androidx.activity.compose.setContent
import androidx.activity.result.contract.ActivityResultContracts
import androidx.compose.foundation.background
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.ui.Modifier
import androidx.core.content.ContextCompat
import androidx.core.view.WindowCompat
import com.extremecutupnoise.lab.audio.AudioController
import com.extremecutupnoise.lab.ui.Ecunl
import com.extremecutupnoise.lab.ui.EcunlTheme
import com.extremecutupnoise.lab.ui.RackScreen

class MainActivity : ComponentActivity() {

    // O motor pertence à aplicação, não à Activity: continua a tocar com o
    // ecrã bloqueado e sobrevive a mudanças de configuração.
    private val controller: AudioController
        get() = (application as EcunlApp).controller

    private val notificationPermission =
        registerForActivityResult(ActivityResultContracts.RequestPermission()) { }

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        WindowCompat.setDecorFitsSystemWindows(window, false)
        window.addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON)

        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.TIRAMISU &&
            ContextCompat.checkSelfPermission(this, Manifest.permission.POST_NOTIFICATIONS) !=
            PackageManager.PERMISSION_GRANTED
        ) {
            notificationPermission.launch(Manifest.permission.POST_NOTIFICATIONS)
        }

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
}
