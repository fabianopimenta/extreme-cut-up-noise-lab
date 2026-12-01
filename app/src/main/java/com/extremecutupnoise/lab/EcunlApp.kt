package com.extremecutupnoise.lab

import android.app.Application
import com.extremecutupnoise.lab.audio.AudioController

/**
 * O motor de áudio vive no processo, não na Activity: assim continua a tocar
 * com o ecrã bloqueado ou noutra aplicação, e sobrevive a mudanças de
 * configuração sem reabrir o stream.
 */
class EcunlApp : Application() {

    lateinit var controller: AudioController
        private set

    override fun onCreate() {
        super.onCreate()
        controller = AudioController(this)
    }
}
