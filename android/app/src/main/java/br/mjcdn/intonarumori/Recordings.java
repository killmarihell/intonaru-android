package br.mjcdn.intonarumori;

import android.content.ContentResolver;
import android.content.ContentUris;
import android.content.ContentValues;
import android.content.Context;
import android.database.Cursor;
import android.net.Uri;
import android.os.Environment;
import android.provider.MediaStore;

import java.io.File;
import java.io.FileInputStream;
import java.io.IOException;
import java.io.InputStream;
import java.io.OutputStream;

/** Copia uma gravacao para Musica/INTONARUMORI (MediaStore, Android 10+: sem permissao). */
final class Recordings {
    private static final String FOLDER = Environment.DIRECTORY_MUSIC + "/INTONARUMORI/";

    static Uri export(Context c, File wav) throws IOException {
        ContentResolver r = c.getContentResolver();
        Uri base = MediaStore.Audio.Media.getContentUri(MediaStore.VOLUME_EXTERNAL_PRIMARY);
        // ja foi salva (mesmo nome e tamanho)? reaproveita
        try (Cursor q = r.query(base, new String[] { MediaStore.Audio.Media._ID },
                MediaStore.Audio.Media.DISPLAY_NAME + "=? AND " + MediaStore.Audio.Media.RELATIVE_PATH + "=? AND "
                        + MediaStore.Audio.Media.SIZE + "=?",
                new String[] { wav.getName(), FOLDER, String.valueOf(wav.length()) }, null)) {
            if (q != null && q.moveToFirst()) return ContentUris.withAppendedId(base, q.getLong(0));
        }
        ContentValues v = new ContentValues();
        v.put(MediaStore.Audio.Media.DISPLAY_NAME, wav.getName());
        v.put(MediaStore.Audio.Media.MIME_TYPE, "audio/x-wav");
        v.put(MediaStore.Audio.Media.RELATIVE_PATH, FOLDER);
        v.put(MediaStore.Audio.Media.IS_PENDING, 1);
        Uri uri = r.insert(base, v);
        if (uri == null) throw new IOException("MediaStore recusou o arquivo");
        try (InputStream in = new FileInputStream(wav); OutputStream out = r.openOutputStream(uri)) {
            if (out == null) throw new IOException("sem acesso ao arquivo de destino");
            byte[] b = new byte[65536];
            int n;
            while ((n = in.read(b)) > 0) out.write(b, 0, n);
        } catch (IOException e) {
            r.delete(uri, null, null);
            throw e;
        }
        ContentValues done = new ContentValues();
        done.put(MediaStore.Audio.Media.IS_PENDING, 0);
        r.update(uri, done, null, null);
        return uri;
    }
}
