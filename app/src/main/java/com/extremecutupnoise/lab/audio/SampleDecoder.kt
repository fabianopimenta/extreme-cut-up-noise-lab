package com.extremecutupnoise.lab.audio

import android.content.Context
import android.media.MediaCodec
import android.media.MediaExtractor
import android.media.MediaFormat
import android.net.Uri
import java.nio.ByteOrder

/**
 * Descodifica MP3/WAV/OGG/FLAC para PCM mono em 48 kHz, pronto a enviar para
 * o buffer pre-alocado de uma lane no motor nativo.
 *
 * Corre sempre fora do thread de audio (Dispatchers.IO): pode alocar, ler
 * ficheiros e bloquear. O buffer devolvido e truncado a
 * [AudioController.MAX_SAMPLE_FRAMES] frames.
 */
object SampleDecoder {

    private const val TARGET_RATE = 48000
    private const val MAX_FRAMES = 720000

    /** Descodifica a Uri e devolve PCM mono a 48 kHz, ou null em caso de erro. */
    fun decode(context: Context, uri: Uri): FloatArray? {
        val extractor = MediaExtractor()
        var codec: MediaCodec? = null
        try {
            extractor.setDataSource(context, uri, null)

            var trackIndex = -1
            var format: MediaFormat? = null
            for (i in 0 until extractor.trackCount) {
                val candidate = extractor.getTrackFormat(i)
                val mime = candidate.getString(MediaFormat.KEY_MIME) ?: continue
                if (mime.startsWith("audio/")) {
                    trackIndex = i
                    format = candidate
                    break
                }
            }
            if (trackIndex < 0 || format == null) return null
            extractor.selectTrack(trackIndex)

            val mime = format.getString(MediaFormat.KEY_MIME) ?: return null
            var sampleRate = format.safeInt(MediaFormat.KEY_SAMPLE_RATE, 44100)
            var channelCount = format.safeInt(MediaFormat.KEY_CHANNEL_COUNT, 2)

            codec = MediaCodec.createDecoderByType(mime)
            codec.configure(format, null, null, 0)
            codec.start()

            val builder = MonoBuilder()
            val info = MediaCodec.BufferInfo()
            var inputDone = false
            var outputDone = false

            while (!outputDone) {
                if (!inputDone) {
                    val inputIndex = codec.dequeueInputBuffer(10_000L)
                    if (inputIndex >= 0) {
                        val inputBuffer = codec.getInputBuffer(inputIndex)
                        if (inputBuffer == null) {
                            inputDone = true
                        } else {
                            val size = extractor.readSampleData(inputBuffer, 0)
                            if (size < 0) {
                                codec.queueInputBuffer(
                                    inputIndex, 0, 0, 0L,
                                    MediaCodec.BUFFER_FLAG_END_OF_STREAM,
                                )
                                inputDone = true
                            } else {
                                codec.queueInputBuffer(
                                    inputIndex, 0, size, extractor.sampleTime, 0,
                                )
                                extractor.advance()
                            }
                        }
                    }
                }

                when (val outputIndex = codec.dequeueOutputBuffer(info, 10_000L)) {
                    MediaCodec.INFO_OUTPUT_FORMAT_CHANGED -> {
                        val outFormat = codec.outputFormat
                        sampleRate = outFormat.safeInt(MediaFormat.KEY_SAMPLE_RATE, sampleRate)
                        channelCount =
                            outFormat.safeInt(MediaFormat.KEY_CHANNEL_COUNT, channelCount)
                    }
                    MediaCodec.INFO_TRY_AGAIN_LATER -> Unit
                    MediaCodec.INFO_OUTPUT_BUFFERS_CHANGED -> Unit
                    else -> {
                        if (outputIndex >= 0) {
                            val outputBuffer = codec.getOutputBuffer(outputIndex)
                            if (outputBuffer != null && info.size > 0) {
                                outputBuffer.position(info.offset)
                                outputBuffer.limit(info.offset + info.size)
                                val samples = outputBuffer.order(ByteOrder.LITTLE_ENDIAN)
                                    .asShortBuffer()
                                val channels = channelCount.coerceAtLeast(1)
                                val frames = samples.remaining() / channels
                                for (f in 0 until frames) {
                                    var sum = 0.0f
                                    for (c in 0 until channels) {
                                        sum += samples.get(f * channels + c) / 32768.0f
                                    }
                                    builder.add(sum / channels)
                                    if (builder.size >= MAX_FRAMES) break
                                }
                            }
                            codec.releaseOutputBuffer(outputIndex, false)
                            if (info.flags and MediaCodec.BUFFER_FLAG_END_OF_STREAM != 0) {
                                outputDone = true
                            }
                        }
                    }
                }

                if (builder.size >= MAX_FRAMES) outputDone = true
            }

            if (builder.size == 0) return null
            return resampleToTarget(builder.toArray(), sampleRate)
        } catch (t: Throwable) {
            return null
        } finally {
            try {
                codec?.stop()
            } catch (_: Throwable) {
            }
            try {
                codec?.release()
            } catch (_: Throwable) {
            }
            try {
                extractor.release()
            } catch (_: Throwable) {
            }
        }
    }

    private fun resampleToTarget(input: FloatArray, sourceRate: Int): FloatArray {
        val rate = if (sourceRate > 0) sourceRate else TARGET_RATE
        val outLength = if (rate == TARGET_RATE) {
            input.size
        } else {
            ((input.size.toDouble() * TARGET_RATE / rate).toInt()).coerceAtLeast(1)
        }
        val capped = outLength.coerceAtMost(MAX_FRAMES)
        val output = FloatArray(capped)
        if (rate == TARGET_RATE) {
            input.copyInto(output, 0, 0, capped)
            return output
        }
        val step = rate.toDouble() / TARGET_RATE
        for (i in 0 until capped) {
            val pos = i * step
            val i0 = pos.toInt().coerceIn(0, input.size - 1)
            val i1 = (i0 + 1).coerceAtMost(input.size - 1)
            val frac = (pos - i0).toFloat()
            output[i] = input[i0] * (1f - frac) + input[i1] * frac
        }
        return output
    }

    private fun MediaFormat.safeInt(key: String, fallback: Int): Int =
        try {
            if (containsKey(key)) getInteger(key) else fallback
        } catch (t: Throwable) {
            fallback
        }

    /** Buffer float crescente, sem boxing. */
    private class MonoBuilder {
        private var data = FloatArray(1 shl 16)
        var size: Int = 0
            private set

        fun add(value: Float) {
            if (size == data.size) {
                data = data.copyOf(data.size * 2)
            }
            data[size++] = value
        }

        fun toArray(): FloatArray = data.copyOf(size)
    }
}
