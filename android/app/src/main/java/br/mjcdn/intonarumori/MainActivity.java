package br.mjcdn.intonarumori;

import android.app.Activity;
import android.app.AlertDialog;
import android.content.BroadcastReceiver;
import android.content.Context;
import android.content.Intent;
import android.content.IntentFilter;
import android.content.SharedPreferences;
import android.hardware.Sensor;
import android.hardware.SensorEvent;
import android.hardware.SensorEventListener;
import android.hardware.SensorManager;
import android.media.AudioFocusRequest;
import android.media.AudioManager;
import android.net.Uri;
import android.os.Bundle;
import android.text.InputFilter;
import android.view.HapticFeedbackConstants;
import android.view.View;
import android.widget.EditText;
import android.widget.Toast;

import java.io.File;
import java.io.IOException;

public final class MainActivity extends Activity implements SynthView.Host, SensorEventListener {
    private SynthView view;
    private final AudioEngine engine = new AudioEngine();
    private AudioManager audioManager;
    private AudioFocusRequest focus;
    private SensorManager sensors;
    private boolean tiltOn;
    private float baseX, baseY;
    private boolean haveBase;

    /** Fone desconectado: para o som (noise no alto-falante de surpresa e ruim). */
    private final BroadcastReceiver noisy = new BroadcastReceiver() {
        @Override public void onReceive(Context c, Intent i) { Native.stop(); }
    };

    @Override protected void onCreate(Bundle state) {
        super.onCreate(state);
        Native.init(getFilesDir().getAbsolutePath(), (int) System.nanoTime());
        view = new SynthView(this, this);
        setContentView(view);
        setVolumeControlStream(AudioManager.STREAM_MUSIC);       // botoes de volume do celular = volume do app
        audioManager = (AudioManager) getSystemService(Context.AUDIO_SERVICE);
        sensors = (SensorManager) getSystemService(Context.SENSOR_SERVICE);
        focus = new AudioFocusRequest.Builder(AudioManager.AUDIOFOCUS_GAIN)
                .setOnAudioFocusChangeListener(change -> { if (change < 0) Native.stop(); })   // ligacao etc.
                .build();
        if (state == null) warnVolume();
    }

    /** Aviso de ouvido: aparece so na primeira vez que o app abre (depois de tocar em "Entendi"). */
    private void warnVolume() {
        final SharedPreferences prefs = getSharedPreferences("aviso", Context.MODE_PRIVATE);
        if (prefs.getBoolean("volume_ok", false)) return;
        new AlertDialog.Builder(this)
                .setTitle("Cuidado com o volume")
                .setMessage("Harsh noise é MUITO alto e pode machucar o ouvido, principalmente com fone.\n\n"
                        + "• Comece com o volume do celular BAIXO e aumente aos poucos.\n"
                        + "• O app abre com o som parado: toque em START quando estiver pronto.\n"
                        + "• GAIN acima de 100% é bem mais forte (entra um limitador).")
                .setCancelable(false)
                .setPositiveButton("Entendi", (d, w) -> prefs.edit().putBoolean("volume_ok", true).apply())
                .setOnDismissListener(d -> immersive())
                .show();
    }

    @Override protected void onResume() {
        super.onResume();
        immersive();
        audioManager.requestAudioFocus(focus);
        registerReceiver(noisy, new IntentFilter(AudioManager.ACTION_AUDIO_BECOMING_NOISY));
        engine.start();
        view.startFrames();
    }

    @Override protected void onPause() {
        view.stopFrames();
        setTilt(false);
        engine.stop();                 // primeiro para as threads...
        Native.background();           // ...depois para o som, fecha a gravacao e salva os ajustes
        unregisterReceiver(noisy);
        audioManager.abandonAudioFocusRequest(focus);
        super.onPause();
    }

    @Override public void onWindowFocusChanged(boolean has) {
        super.onWindowFocusChanged(has);
        if (has) immersive();
    }

    @SuppressWarnings("deprecation")
    private void immersive() {
        getWindow().getDecorView().setSystemUiVisibility(
                View.SYSTEM_UI_FLAG_IMMERSIVE_STICKY | View.SYSTEM_UI_FLAG_FULLSCREEN
                        | View.SYSTEM_UI_FLAG_HIDE_NAVIGATION | View.SYSTEM_UI_FLAG_LAYOUT_STABLE);
    }

    @SuppressWarnings("deprecation")
    @Override public void onBackPressed() {
        if (!Native.back()) super.onBackPressed();
    }

    /* ---------------- pedidos vindos do C ---------------- */
    @Override public void onFlags(int flags) {
        if ((flags & 4) != 0) view.performHapticFeedback(HapticFeedbackConstants.KEYBOARD_TAP);
        view.setKeepScreenOn((flags & 8) != 0);
        setTilt((flags & 16) != 0);
        if ((flags & 3) == 1) askRename();
        if ((flags & 3) == 2) askShare();
    }

    private void askRename() {
        String path = Native.selectedPath();
        if (path == null) return;
        String name = new File(path).getName();
        if (name.toLowerCase().endsWith(".wav")) name = name.substring(0, name.length() - 4);
        final EditText edit = new EditText(this);
        edit.setSingleLine(true);
        edit.setFilters(new InputFilter[] { new InputFilter.LengthFilter(15) });
        edit.setText(name.length() > 15 ? name.substring(0, 15) : name);
        edit.selectAll();
        new AlertDialog.Builder(this)
                .setTitle("Nome da gravação")
                .setView(edit)
                .setNegativeButton("Cancelar", null)
                .setPositiveButton("OK", (d, w) -> {
                    if (!Native.rename(edit.getText().toString())) toast("Não deu para renomear");
                })
                .setOnDismissListener(d -> immersive())
                .show();
    }

    private void askShare() {
        String path = Native.selectedPath();
        if (path == null) return;
        final File wav = new File(path);
        new AlertDialog.Builder(this)
                .setTitle(wav.getName())
                .setItems(new String[] { "Salvar em Música/INTONARUMORI", "Compartilhar..." },
                        (d, which) -> export(wav, which == 1))
                .setOnDismissListener(d -> immersive())
                .show();
    }

    private void export(File wav, boolean share) {
        new Thread(() -> {
            try {
                Uri uri = Recordings.export(this, wav);
                runOnUiThread(() -> {
                    if (!share) { toast("Salvo em Música/INTONARUMORI"); return; }
                    Intent send = new Intent(Intent.ACTION_SEND);
                    send.setType("audio/x-wav");
                    send.putExtra(Intent.EXTRA_STREAM, uri);
                    send.addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION);
                    startActivity(Intent.createChooser(send, "Compartilhar gravação"));
                });
            } catch (IOException | RuntimeException e) {
                runOnUiThread(() -> toast("Erro ao salvar: " + e.getMessage()));
            }
        }, "export").start();
    }

    private void toast(String s) { Toast.makeText(this, s, Toast.LENGTH_SHORT).show(); }

    /* ---------------- STICK por inclinacao ---------------- */
    private void setTilt(boolean on) {
        if (on == tiltOn) return;
        Sensor acc = sensors.getDefaultSensor(Sensor.TYPE_ACCELEROMETER);
        if (on && acc != null) {
            haveBase = false;                      // a posicao atual da mao vira o "centro"
            sensors.registerListener(this, acc, SensorManager.SENSOR_DELAY_GAME);
            tiltOn = true;
        } else if (!on) {
            sensors.unregisterListener(this);
            Native.tilt(0, 0);
            tiltOn = false;
        }
    }

    @Override public void onSensorChanged(SensorEvent e) {
        if (!haveBase) { baseX = e.values[0]; baseY = e.values[1]; haveBase = true; }
        // ~30 graus de inclinacao = curso total. Direita = bend para cima; topo para longe = mais drive.
        Native.tilt(-(e.values[0] - baseX) / 4.9f, -(e.values[1] - baseY) / 4.9f);
    }

    @Override public void onAccuracyChanged(Sensor s, int accuracy) { }
}
