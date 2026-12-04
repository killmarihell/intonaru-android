package br.mjcdn.intonarumori;

import android.media.AudioAttributes;
import android.media.AudioFormat;
import android.media.AudioTrack;
import android.os.Process;

/** Duas threads: uma toca (AudioTrack), outra grava/le o WAV no armazenamento. */
final class AudioEngine {
    private volatile boolean alive;
    private Thread audio, disk;

    void start() {
        if (alive) return;
        alive = true;
        audio = new Thread(this::play, "audio");
        disk = new Thread(() -> {
            while (alive) {
                Native.pump();
                try { Thread.sleep(10); } catch (InterruptedException e) { return; }
            }
        }, "disk");
        audio.start();
        disk.start();
    }

    void stop() {
        alive = false;
        try {
            if (audio != null) audio.join(1000);
            if (disk != null) disk.join(1000);
        } catch (InterruptedException e) {
            Thread.currentThread().interrupt();
        }
        audio = null;
        disk = null;
    }

    private void play() {
        Process.setThreadPriority(Process.THREAD_PRIORITY_URGENT_AUDIO);
        int min = AudioTrack.getMinBufferSize(Native.RATE, AudioFormat.CHANNEL_OUT_STEREO, AudioFormat.ENCODING_PCM_16BIT);
        AudioTrack track = new AudioTrack.Builder()
                .setAudioAttributes(new AudioAttributes.Builder()
                        .setUsage(AudioAttributes.USAGE_MEDIA)
                        .setContentType(AudioAttributes.CONTENT_TYPE_MUSIC)
                        .build())
                .setAudioFormat(new AudioFormat.Builder()
                        .setSampleRate(Native.RATE)
                        .setChannelMask(AudioFormat.CHANNEL_OUT_STEREO)
                        .setEncoding(AudioFormat.ENCODING_PCM_16BIT)
                        .build())
                .setTransferMode(AudioTrack.MODE_STREAM)
                .setPerformanceMode(AudioTrack.PERFORMANCE_MODE_LOW_LATENCY)   // pede o caminho rapido do Android (e um pedido: o aparelho decide)
                .setBufferSizeInBytes(Math.max(min, Native.BLOCK * 4 * 4))
                .build();
        short[] buf = new short[Native.BLOCK * 2];
        track.play();
        while (alive) {
            Native.audio(buf);
            if (track.write(buf, 0, buf.length) < 0) break;     // bloqueia: e o relogio do audio
        }
        track.pause();
        track.flush();
        track.release();
    }
}
