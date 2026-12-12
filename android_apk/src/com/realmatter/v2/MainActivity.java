package com.realmatter.v2;

import android.app.Activity;
import android.graphics.Bitmap;
import android.graphics.Canvas;
import android.graphics.Color;
import android.graphics.Paint;
import android.graphics.Rect;
import android.os.Bundle;
import android.view.Gravity;
import android.view.MotionEvent;
import android.view.SurfaceHolder;
import android.view.SurfaceView;
import android.view.View;
import android.widget.Button;
import android.widget.HorizontalScrollView;
import android.widget.LinearLayout;
import android.widget.TextView;

public class MainActivity extends Activity implements Runnable {
    private static final int SIM_W = 144;
    private static final int SIM_H = 216;

    private SurfaceView surfaceView;
    private TextView hudText;
    private LinearLayout elementBar;
    private Thread renderThread;
    private volatile boolean running = false;
    private volatile boolean paused = false;

    private final Object simLock = new Object();
    private int[] pixelBuffer;
    private Bitmap frameBitmap;

    private volatile int selectedMaterialId = 151; // default sand
    private volatile String selectedLabel = "SND (sand)";
    private volatile int brushRadius = 3;
    private int activeCategoryFilter = -1; // -1 = All, 6 = Chemical (118 elements)

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);

        synchronized (simLock) {
            NativeEngine.nativeInit(SIM_W, SIM_H);
            pixelBuffer = new int[SIM_W * SIM_H];
            frameBitmap = Bitmap.createBitmap(SIM_W, SIM_H, Bitmap.Config.ARGB_8888);
        }

        LinearLayout root = new LinearLayout(this);
        root.setOrientation(LinearLayout.VERTICAL);
        root.setBackgroundColor(Color.parseColor("#0B0E14"));

        // HUD Bar
        LinearLayout topBar = new LinearLayout(this);
        topBar.setOrientation(LinearLayout.HORIZONTAL);
        topBar.setPadding(16, 12, 16, 8);
        topBar.setGravity(Gravity.CENTER_VERTICAL);

        hudText = new TextView(this);
        hudText.setTextColor(Color.WHITE);
        hudText.setTextSize(13f);
        hudText.setLayoutParams(new LinearLayout.LayoutParams(0, LinearLayout.LayoutParams.WRAP_CONTENT, 1f));
        topBar.addView(hudText);

        Button btnPause = new Button(this);
        btnPause.setText("Pause");
        btnPause.setOnClickListener(v -> {
            paused = !paused;
            btnPause.setText(paused ? "Play" : "Pause");
        });
        topBar.addView(btnPause);

        Button btnBrush = new Button(this);
        btnBrush.setText("Size:3");
        btnBrush.setOnClickListener(v -> {
            brushRadius = (brushRadius == 2) ? 4 : (brushRadius == 4 ? 7 : 2);
            btnBrush.setText("Size:" + brushRadius);
        });
        topBar.addView(btnBrush);

        Button btnClear = new Button(this);
        btnClear.setText("Clear");
        btnClear.setOnClickListener(v -> {
            synchronized (simLock) {
                NativeEngine.nativeClear();
            }
        });
        topBar.addView(btnClear);

        root.addView(topBar);

        // Simulation SurfaceView
        surfaceView = new SurfaceView(this);
        surfaceView.setLayoutParams(new LinearLayout.LayoutParams(
                LinearLayout.LayoutParams.MATCH_PARENT, 0, 1f));
        surfaceView.setOnTouchListener((v, event) -> handleTouch(v, event));
        root.addView(surfaceView);

        // Category Filter Bar
        HorizontalScrollView catScroll = new HorizontalScrollView(this);
        LinearLayout catBar = new LinearLayout(this);
        catBar.setOrientation(LinearLayout.HORIZONTAL);
        String[] catNames = {"All (145)", "Basic", "Solid", "Liquid", "Gas", "Energy", "Radioactive", "Chemical (118)"};
        int[] catValues = {-1, 0, 1, 2, 3, 4, 5, 6};
        for (int i = 0; i < catNames.length; i++) {
            final int filterVal = catValues[i];
            Button b = new Button(this);
            b.setText(catNames[i]);
            b.setTextSize(11f);
            b.setOnClickListener(v -> {
                activeCategoryFilter = filterVal;
                rebuildElementButtons();
            });
            catBar.addView(b);
        }
        catScroll.addView(catBar);
        root.addView(catScroll);

        // Element Selector Bar
        HorizontalScrollView elemScroll = new HorizontalScrollView(this);
        elementBar = new LinearLayout(this);
        elementBar.setOrientation(LinearLayout.HORIZONTAL);
        elemScroll.addView(elementBar);
        root.addView(elemScroll);

        rebuildElementButtons();
        setContentView(root);
    }

    private void rebuildElementButtons() {
        elementBar.removeAllViews();
        int count;
        synchronized (simLock) {
            count = NativeEngine.nativeGetElementCount();
        }
        for (int i = 0; i < count; i++) {
            final int id;
            final int cat;
            final String label;
            synchronized (simLock) {
                id = NativeEngine.nativeGetElementId(i);
                cat = NativeEngine.nativeGetElementCategory(i);
                label = NativeEngine.nativeGetElementLabel(i);
            }
            if (activeCategoryFilter != -1 && cat != activeCategoryFilter) {
                continue;
            }
            Button btn = new Button(this);
            btn.setText(label);
            btn.setTextSize(11f);
            btn.setOnClickListener(v -> {
                selectedMaterialId = id;
                selectedLabel = label;
            });
            elementBar.addView(btn);
        }
    }

    private boolean handleTouch(View v, MotionEvent event) {
        int action = event.getActionMasked();
        if (action == MotionEvent.ACTION_DOWN || action == MotionEvent.ACTION_MOVE) {
            int vw = v.getWidth();
            int vh = v.getHeight();
            if (vw > 0 && vh > 0) {
                int pointers = event.getPointerCount();
                synchronized (simLock) {
                    for (int p = 0; p < pointers; p++) {
                        float sx = (event.getX(p) / vw) * SIM_W;
                        float sy = (event.getY(p) / vh) * SIM_H;
                        NativeEngine.nativeSpawnBrush(selectedMaterialId, sx, sy, brushRadius);
                    }
                }
            }
            return true;
        }
        return false;
    }

    @Override
    protected void onResume() {
        super.onResume();
        running = true;
        renderThread = new Thread(this, "RealmatterRenderThread");
        renderThread.start();
    }

    @Override
    protected void onPause() {
        running = false;
        if (renderThread != null) {
            try {
                renderThread.join(500);
            } catch (InterruptedException ignored) {}
        }
        super.onPause();
    }

    @Override
    public void run() {
        Paint paint = new Paint();
        paint.setFilterBitmap(false);
        Rect dstRect = new Rect();
        long lastTime = System.nanoTime();

        while (running) {
            SurfaceHolder holder = surfaceView.getHolder();
            if (!holder.getSurface().isValid()) {
                try { Thread.sleep(16); } catch (InterruptedException ignored) {}
                continue;
            }

            long now = System.nanoTime();
            float dt = (now - lastTime) / 1_000_000_000.0f;
            lastTime = now;

            int activeParticles;
            synchronized (simLock) {
                if (!paused) {
                    NativeEngine.nativeStep(dt);
                }
                NativeEngine.nativeRenderPixels(pixelBuffer);
                frameBitmap.setPixels(pixelBuffer, 0, SIM_W, 0, 0, SIM_W, SIM_H);
                activeParticles = NativeEngine.nativeGetActiveCount();
            }

            Canvas canvas = holder.lockCanvas();
            if (canvas != null) {
                try {
                    dstRect.set(0, 0, canvas.getWidth(), canvas.getHeight());
                    canvas.drawBitmap(frameBitmap, null, dstRect, paint);
                } finally {
                    holder.unlockCanvasAndPost(canvas);
                }
            }

            final int countCopy = activeParticles;
            runOnUiThread(() -> hudText.setText(
                    "REALMATTER v2.0 | " + selectedLabel + " | Particles: " + countCopy));

            try {
                Thread.sleep(16);
            } catch (InterruptedException ignored) {}
        }
    }
}
