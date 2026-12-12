package com.realmatter.v2;

import android.app.Activity;
import android.content.pm.ActivityInfo;
import android.graphics.Bitmap;
import android.graphics.Canvas;
import android.graphics.Color;
import android.graphics.Paint;
import android.graphics.Rect;
import android.graphics.Typeface;
import android.graphics.drawable.GradientDrawable;
import android.os.Bundle;
import android.view.Gravity;
import android.view.MotionEvent;
import android.view.SurfaceHolder;
import android.view.SurfaceView;
import android.view.View;
import android.view.WindowManager;
import android.widget.HorizontalScrollView;
import android.widget.LinearLayout;
import android.widget.ScrollView;
import android.widget.TextView;
import java.util.ArrayList;
import java.util.List;

public class MainActivity extends Activity implements Runnable {
    // สัดส่วนแนวนอน 16:9 เต็มจอ
    private static final int SIM_W = 240;
    private static final int SIM_H = 136;

    private SurfaceView surfaceView;
    private TextView hudTitleText;
    private TextView hudStatsText;
    private View hudColorDot;
    private LinearLayout categoryTabRow;
    private LinearLayout elementGridContainer;
    private Thread renderThread;
    private volatile boolean running = false;
    private volatile boolean paused = false;

    private final Object simLock = new Object();
    private int[] pixelBuffer;
    private Bitmap frameBitmap;

    private volatile int selectedMaterialId = 66; // default Water
    private volatile String selectedDisplayName = "H2O - water";
    private volatile int selectedColor = 0xFF1E90FF;
    private volatile int brushRadius = 3;
    private int activeCategoryFilter = -1;

    private final List<View> categoryChips = new ArrayList<>();
    private final List<View> elementCards = new ArrayList<>();
    private final List<Integer> elementCardIds = new ArrayList<>();
    private final List<Integer> elementCardColors = new ArrayList<>();

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);

        // บังคับแนวนอน 100% และเต็มหน้าจอไม่ให้แถบระบบบัง
        setRequestedOrientation(ActivityInfo.SCREEN_ORIENTATION_SENSOR_LANDSCAPE);
        getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
        hideSystemBars();

        synchronized (simLock) {
            NativeEngine.nativeInit(getAssets(), SIM_W, SIM_H);
            pixelBuffer = new int[SIM_W * SIM_H];
            frameBitmap = Bitmap.createBitmap(SIM_W, SIM_H, Bitmap.Config.ARGB_8888);
        }

        // โครงสร้างหลักแนวนอน (ซ้าย: พื้นที่จำลอง 72%, ขวา: แผงควบคุม & เลือกธาตุ 28%)
        LinearLayout root = new LinearLayout(this);
        root.setOrientation(LinearLayout.HORIZONTAL);
        root.setBackgroundColor(Color.parseColor("#090D14"));

        // === ฝั่งซ้าย: หน้าจอ Simulation + HUD ด้านบน ===
        LinearLayout leftPane = new LinearLayout(this);
        leftPane.setOrientation(LinearLayout.VERTICAL);
        leftPane.setLayoutParams(new LinearLayout.LayoutParams(0, LinearLayout.LayoutParams.MATCH_PARENT, 0.70f));

        // HUD Bar ด้านบนแบบโปร่งเข้ม
        LinearLayout hudBar = new LinearLayout(this);
        hudBar.setOrientation(LinearLayout.HORIZONTAL);
        hudBar.setGravity(Gravity.CENTER_VERTICAL);
        hudBar.setPadding(dp(10), dp(6), dp(10), dp(6));
        hudBar.setBackgroundColor(Color.parseColor("#111827"));

        hudColorDot = new View(this);
        LinearLayout.LayoutParams dotLp = new LinearLayout.LayoutParams(dp(14), dp(14));
        dotLp.rightMargin = dp(8);
        hudColorDot.setLayoutParams(dotLp);
        hudColorDot.setBackground(makeRoundedBg(selectedColor, Color.WHITE, dp(4), dp(1)));
        hudBar.addView(hudColorDot);

        LinearLayout titleCol = new LinearLayout(this);
        titleCol.setOrientation(LinearLayout.VERTICAL);
        titleCol.setLayoutParams(new LinearLayout.LayoutParams(0, LinearLayout.LayoutParams.WRAP_CONTENT, 1f));

        hudTitleText = new TextView(this);
        hudTitleText.setText("REALMATTER v2.0  |  " + selectedDisplayName);
        hudTitleText.setTextColor(Color.WHITE);
        hudTitleText.setTextSize(12f);
        hudTitleText.setTypeface(Typeface.DEFAULT_BOLD);
        titleCol.addView(hudTitleText);

        hudStatsText = new TextView(this);
        hudStatsText.setText("Particles: 0");
        hudStatsText.setTextColor(Color.parseColor("#9CA3AF"));
        hudStatsText.setTextSize(10f);
        titleCol.addView(hudStatsText);

        hudBar.addView(titleCol);

        TextView btnPause = makeActionPill("PAUSE", "#1F2937", "#374151");
        btnPause.setOnClickListener(v -> {
            paused = !paused;
            btnPause.setText(paused ? "PLAY" : "PAUSE");
            btnPause.setBackground(makeRoundedBg(
                    Color.parseColor(paused ? "#065F46" : "#1F2937"),
                    Color.parseColor(paused ? "#10B981" : "#374151"),
                    dp(8), dp(1)));
        });
        hudBar.addView(btnPause);

        TextView btnBrush = makeActionPill("BRUSH: 3", "#1F2937", "#374151");
        btnBrush.setOnClickListener(v -> {
            brushRadius = (brushRadius == 2) ? 3 : (brushRadius == 3 ? 5 : (brushRadius == 5 ? 8 : 2));
            btnBrush.setText("BRUSH: " + brushRadius);
        });
        hudBar.addView(btnBrush);

        TextView btnClear = makeActionPill("CLEAR", "#7F1D1D", "#EF4444");
        btnClear.setOnClickListener(v -> {
            synchronized (simLock) {
                NativeEngine.nativeClear();
            }
        });
        hudBar.addView(btnClear);

        leftPane.addView(hudBar);

        surfaceView = new SurfaceView(this);
        surfaceView.setLayoutParams(new LinearLayout.LayoutParams(
                LinearLayout.LayoutParams.MATCH_PARENT, 0, 1f));
        surfaceView.setOnTouchListener((v, event) -> handleTouch(v, event));
        leftPane.addView(surfaceView);

        root.addView(leftPane);

        // เส้นแบ่งแนวตั้ง
        View divider = new View(this);
        divider.setLayoutParams(new LinearLayout.LayoutParams(dp(1), LinearLayout.LayoutParams.MATCH_PARENT));
        divider.setBackgroundColor(Color.parseColor("#1F2937"));
        root.addView(divider);

        // === ฝั่งขวา: แผงเลือกหมวดหมู่และธาตุแบบการ์ดสี ===
        LinearLayout rightPane = new LinearLayout(this);
        rightPane.setOrientation(LinearLayout.VERTICAL);
        rightPane.setBackgroundColor(Color.parseColor("#0F172A"));
        rightPane.setPadding(dp(8), dp(6), dp(8), dp(6));
        rightPane.setLayoutParams(new LinearLayout.LayoutParams(0, LinearLayout.LayoutParams.MATCH_PARENT, 0.30f));

        TextView panelHeader = new TextView(this);
        panelHeader.setText("ELEMENTS PALETTE");
        panelHeader.setTextColor(Color.parseColor("#38BDF8"));
        panelHeader.setTextSize(11f);
        panelHeader.setTypeface(Typeface.DEFAULT_BOLD);
        panelHeader.setPadding(dp(2), 0, 0, dp(4));
        rightPane.addView(panelHeader);

        // แถบหมวดหมู่เลื่อนซ้ายขวา
        HorizontalScrollView catScroll = new HorizontalScrollView(this);
        catScroll.setHorizontalScrollBarEnabled(false);
        LinearLayout.LayoutParams catScrollLp = new LinearLayout.LayoutParams(
                LinearLayout.LayoutParams.MATCH_PARENT, LinearLayout.LayoutParams.WRAP_CONTENT);
        catScrollLp.bottomMargin = dp(6);
        catScroll.setLayoutParams(catScrollLp);

        categoryTabRow = new LinearLayout(this);
        categoryTabRow.setOrientation(LinearLayout.HORIZONTAL);
        String[] catNames = {"All (181)", "Subatomic", "Radioactive (24)", "Basic", "Solid", "Liquid", "Gas", "Energy", "Chemical (118)"};
        int[] catValues = {-1, 7, 5, 0, 1, 2, 3, 4, 6};
        for (int i = 0; i < catNames.length; i++) {
            final int filterVal = catValues[i];
            TextView chip = new TextView(this);
            chip.setText(catNames[i]);
            chip.setTextSize(10f);
            chip.setTypeface(Typeface.DEFAULT_BOLD);
            chip.setPadding(dp(10), dp(5), dp(10), dp(5));
            LinearLayout.LayoutParams lp = new LinearLayout.LayoutParams(
                    LinearLayout.LayoutParams.WRAP_CONTENT, LinearLayout.LayoutParams.WRAP_CONTENT);
            lp.rightMargin = dp(5);
            chip.setLayoutParams(lp);
            chip.setTag(filterVal);
            chip.setOnClickListener(v -> {
                activeCategoryFilter = filterVal;
                refreshCategoryStyles();
                rebuildElementGrid();
            });
            categoryChips.add(chip);
            categoryTabRow.addView(chip);
        }
        catScroll.addView(categoryTabRow);
        rightPane.addView(catScroll);

        // ตารางการ์ดธาตุเลื่อนขึ้นลงได้ (2 คอลัมน์)
        ScrollView gridScroll = new ScrollView(this);
        gridScroll.setLayoutParams(new LinearLayout.LayoutParams(
                LinearLayout.LayoutParams.MATCH_PARENT, 0, 1f));
        elementGridContainer = new LinearLayout(this);
        elementGridContainer.setOrientation(LinearLayout.VERTICAL);
        gridScroll.addView(elementGridContainer);
        rightPane.addView(gridScroll);

        root.addView(rightPane);

        refreshCategoryStyles();
        rebuildElementGrid();
        setContentView(root);
    }

    private void refreshCategoryStyles() {
        for (View v : categoryChips) {
            TextView tv = (TextView) v;
            int val = (Integer) tv.getTag();
            boolean active = (val == activeCategoryFilter);
            tv.setTextColor(active ? Color.WHITE : Color.parseColor("#94A3B8"));
            tv.setBackground(makeRoundedBg(
                    Color.parseColor(active ? "#0284C7" : "#1E293B"),
                    Color.parseColor(active ? "#38BDF8" : "#334155"),
                    dp(12), dp(1)));
        }
    }

    private void rebuildElementGrid() {
        elementGridContainer.removeAllViews();
        elementCards.clear();
        elementCardIds.clear();
        elementCardColors.clear();

        int count;
        synchronized (simLock) {
            count = NativeEngine.nativeGetElementCount();
        }

        LinearLayout currentRow = null;
        int colIndex = 0;

        for (int i = 0; i < count; i++) {
            final int id;
            final int cat;
            final int color;
            final String symbol;
            final String name;
            synchronized (simLock) {
                id = NativeEngine.nativeGetElementId(i);
                cat = NativeEngine.nativeGetElementCategory(i);
                color = NativeEngine.nativeGetElementColor(i);
                symbol = NativeEngine.nativeGetElementSymbol(i);
                name = NativeEngine.nativeGetElementName(i);
            }
            if (activeCategoryFilter != -1 && cat != activeCategoryFilter) {
                continue;
            }

            if (colIndex % 2 == 0) {
                currentRow = new LinearLayout(this);
                currentRow.setOrientation(LinearLayout.HORIZONTAL);
                LinearLayout.LayoutParams rowLp = new LinearLayout.LayoutParams(
                        LinearLayout.LayoutParams.MATCH_PARENT, LinearLayout.LayoutParams.WRAP_CONTENT);
                rowLp.bottomMargin = dp(5);
                currentRow.setLayoutParams(rowLp);
                elementGridContainer.addView(currentRow);
            }

            LinearLayout card = new LinearLayout(this);
            card.setOrientation(LinearLayout.HORIZONTAL);
            card.setGravity(Gravity.CENTER_VERTICAL);
            card.setPadding(dp(6), dp(6), dp(6), dp(6));
            LinearLayout.LayoutParams cardLp = new LinearLayout.LayoutParams(
                    0, LinearLayout.LayoutParams.WRAP_CONTENT, 1f);
            if (colIndex % 2 == 0) {
                cardLp.rightMargin = dp(5);
            }
            card.setLayoutParams(cardLp);

            // กล่องสีจริงของธาตุ
            View swatch = new View(this);
            LinearLayout.LayoutParams swLp = new LinearLayout.LayoutParams(dp(16), dp(16));
            swLp.rightMargin = dp(6);
            swatch.setLayoutParams(swLp);
            swatch.setBackground(makeRoundedBg(color, Color.parseColor("#66FFFFFF"), dp(4), dp(1)));
            card.addView(swatch);

            // ข้อความสัญลักษณ์ + ชื่อธาตุ
            LinearLayout textCol = new LinearLayout(this);
            textCol.setOrientation(LinearLayout.VERTICAL);
            textCol.setLayoutParams(new LinearLayout.LayoutParams(0, LinearLayout.LayoutParams.WRAP_CONTENT, 1f));

            TextView symTv = new TextView(this);
            symTv.setText(symbol);
            symTv.setTextColor(Color.WHITE);
            symTv.setTextSize(10.5f);
            symTv.setTypeface(Typeface.DEFAULT_BOLD);
            symTv.setSingleLine(true);
            textCol.addView(symTv);

            TextView nameTv = new TextView(this);
            nameTv.setText(name);
            nameTv.setTextColor(Color.parseColor("#94A3B8"));
            nameTv.setTextSize(9f);
            nameTv.setSingleLine(true);
            textCol.addView(nameTv);

            card.addView(textCol);

            final String display = symbol + " - " + name;
            card.setOnClickListener(v -> {
                selectedMaterialId = id;
                selectedDisplayName = display;
                selectedColor = color;
                hudColorDot.setBackground(makeRoundedBg(selectedColor, Color.WHITE, dp(4), dp(1)));
                refreshCardHighlights();
            });

            elementCards.add(card);
            elementCardIds.add(id);
            elementCardColors.add(color);
            currentRow.addView(card);
            colIndex++;
        }

        // เติมช่องว่างถ้าแถวสุดท้ายมีแค่ 1 การ์ดให้ขนาดเท่ากัน
        if (colIndex % 2 == 1 && currentRow != null) {
            View spacer = new View(this);
            spacer.setLayoutParams(new LinearLayout.LayoutParams(0, dp(1), 1f));
            currentRow.addView(spacer);
        }

        refreshCardHighlights();
    }

    private void refreshCardHighlights() {
        for (int i = 0; i < elementCards.size(); i++) {
            View card = elementCards.get(i);
            int id = elementCardIds.get(i);
            int col = elementCardColors.get(i);
            boolean selected = (id == selectedMaterialId);
            card.setBackground(makeRoundedBg(
                    selected ? blendDark(col, 0.28f) : Color.parseColor("#1E293B"),
                    selected ? col : Color.parseColor("#334155"),
                    dp(8),
                    selected ? dp(2) : dp(1)));
        }
    }

    private int blendDark(int color, float factor) {
        int r = (int) (Color.red(color) * factor + 15 * (1f - factor));
        int g = (int) (Color.green(color) * factor + 23 * (1f - factor));
        int b = (int) (Color.blue(color) * factor + 42 * (1f - factor));
        return Color.rgb(r, g, b);
    }

    private TextView makeActionPill(String label, String bgHex, String borderHex) {
        TextView tv = new TextView(this);
        tv.setText(label);
        tv.setTextColor(Color.WHITE);
        tv.setTextSize(10f);
        tv.setTypeface(Typeface.DEFAULT_BOLD);
        tv.setPadding(dp(10), dp(5), dp(10), dp(5));
        LinearLayout.LayoutParams lp = new LinearLayout.LayoutParams(
                LinearLayout.LayoutParams.WRAP_CONTENT, LinearLayout.LayoutParams.WRAP_CONTENT);
        lp.leftMargin = dp(6);
        tv.setLayoutParams(lp);
        tv.setBackground(makeRoundedBg(Color.parseColor(bgHex), Color.parseColor(borderHex), dp(8), dp(1)));
        return tv;
    }

    private GradientDrawable makeRoundedBg(int fillColor, int strokeColor, int radiusPx, int strokeWidthPx) {
        GradientDrawable gd = new GradientDrawable();
        gd.setShape(GradientDrawable.RECTANGLE);
        gd.setColor(fillColor);
        gd.setCornerRadius(radiusPx);
        gd.setStroke(strokeWidthPx, strokeColor);
        return gd;
    }

    private int dp(int value) {
        return Math.round(value * getResources().getDisplayMetrics().density);
    }

    @SuppressWarnings("deprecation")
    private void hideSystemBars() {
        getWindow().getDecorView().setSystemUiVisibility(
                View.SYSTEM_UI_FLAG_IMMERSIVE_STICKY
                        | View.SYSTEM_UI_FLAG_LAYOUT_STABLE
                        | View.SYSTEM_UI_FLAG_LAYOUT_HIDE_NAVIGATION
                        | View.SYSTEM_UI_FLAG_LAYOUT_FULLSCREEN
                        | View.SYSTEM_UI_FLAG_HIDE_NAVIGATION
                        | View.SYSTEM_UI_FLAG_FULLSCREEN);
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
    public void onWindowFocusChanged(boolean hasFocus) {
        super.onWindowFocusChanged(hasFocus);
        if (hasFocus) {
            hideSystemBars();
        }
    }

    @Override
    protected void onResume() {
        super.onResume();
        hideSystemBars();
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
            final String nameCopy = selectedDisplayName;
            runOnUiThread(() -> {
                hudTitleText.setText("REALMATTER v2.0  |  " + nameCopy);
                hudStatsText.setText("Particles: " + countCopy + "  |  Mode: Landscape 16:9");
            });

            try {
                Thread.sleep(16);
            } catch (InterruptedException ignored) {}
        }
    }
}
