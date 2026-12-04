package br.mjcdn.intonarumori;
public class T {
    public static void main(String[] args) throws Exception {
        Native.init(args[0], 7);
        if (Native.setHeight(860) != 860) throw new AssertionError("altura");
        AudioEngine e = new AudioEngine();          // o mesmo codigo de threads do app
        e.start();
        android.graphics.Bitmap b = new android.graphics.Bitmap();
        long now = 1000; java.util.Random r = new java.util.Random(3);
        Native.back();                              // pula a abertura
        for (int i = 0; i < 3000; i++) {
            now += 33;
            int f = Native.frame(b, now);
            Native.touch(r.nextInt(3), r.nextInt(4), r.nextInt(400), r.nextInt(860), now);
            if ((f & 3) == 1) Native.rename("teste" + i);
            if ((f & 3) == 2) Native.selectedPath();
            if (i % 500 == 499) { Native.stop(); Native.background(); }
            if (i % 3 == 0) Thread.sleep(1);
        }
        e.stop();
        Native.background();
        System.out.println("JNI + THREADS: OK");
    }
}
