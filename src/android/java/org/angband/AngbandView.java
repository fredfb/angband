package org.angband;

import android.content.Context;
import android.graphics.Canvas;
import android.graphics.Paint;
import android.graphics.Rect;
import android.graphics.Typeface;
import android.util.Log;
import android.view.MotionEvent;
import android.view.SurfaceHolder;
import android.view.SurfaceView;

/**
 * Custom view for rendering Angband game screen and touch controls
 */
public class AngbandView extends SurfaceView implements SurfaceHolder.Callback {
    private static final String TAG = "AngbandView";

    private static final int SCREEN_COLS = 80;
    private static final int SCREEN_LINES = 24;

    private AngbandActivity activity;
    private RenderThread renderThread;
    private GameThread gameThread;

    private Paint textPaint;
    private Paint buttonPaint;
    private Paint buttonTextPaint;

    private int charWidth;
    private int charHeight;
    private int screenWidth;
    private int screenHeight;

    private boolean initialized = false;

    public AngbandView(Context context) {
        super(context);

        this.activity = (AngbandActivity) context;

        // Register surface callback
        getHolder().addCallback(this);

        // Set up paints
        textPaint = new Paint();
        textPaint.setAntiAlias(true);
        textPaint.setTypeface(Typeface.MONOSPACE);

        buttonPaint = new Paint();
        buttonPaint.setAntiAlias(true);
        buttonPaint.setStyle(Paint.Style.FILL);

        buttonTextPaint = new Paint();
        buttonTextPaint.setAntiAlias(true);
        buttonTextPaint.setColor(0xFFFFFFFF);
        buttonTextPaint.setTextAlign(Paint.Align.CENTER);

        setFocusable(true);
    }

    @Override
    public void surfaceCreated(SurfaceHolder holder) {
        Log.i(TAG, "surfaceCreated");
    }

    @Override
    public void surfaceChanged(SurfaceHolder holder, int format, int width, int height) {
        Log.i(TAG, "surfaceChanged: " + width + "x" + height);

        screenWidth = width;
        screenHeight = height;

        // Calculate character dimensions
        charWidth = width / SCREEN_COLS;
        charHeight = height / SCREEN_LINES;

        // Adjust text size
        textPaint.setTextSize(charHeight * 0.8f);
        buttonTextPaint.setTextSize(charHeight * 0.5f);

        // Initialize native side
        if (!initialized) {
            boolean success = activity.nativeInit(width, height, activity.getLibPath());
            if (success) {
                initialized = true;

                // Start game thread
                gameThread = new GameThread();
                gameThread.start();

                // Start render thread
                renderThread = new RenderThread(holder);
                renderThread.setRunning(true);
                renderThread.start();

                Log.i(TAG, "Initialization successful");
            } else {
                Log.e(TAG, "Failed to initialize native code");
            }
        }
    }

    @Override
    public void surfaceDestroyed(SurfaceHolder holder) {
        Log.i(TAG, "surfaceDestroyed");

        if (renderThread != null) {
            renderThread.setRunning(false);
            try {
                renderThread.join();
            } catch (InterruptedException e) {
                Log.e(TAG, "Error stopping render thread", e);
            }
        }
    }

    public void onResume() {
        if (renderThread != null && !renderThread.isAlive()) {
            renderThread.setRunning(true);
            renderThread.start();
        }
    }

    public void onPause() {
        if (renderThread != null) {
            renderThread.setRunning(false);
        }
    }

    @Override
    public boolean onTouchEvent(MotionEvent event) {
        int x = (int) event.getX();
        int y = (int) event.getY();

        switch (event.getAction()) {
            case MotionEvent.ACTION_DOWN:
            case MotionEvent.ACTION_MOVE:
                activity.nativeTouchEvent(x, y, true);
                return true;

            case MotionEvent.ACTION_UP:
                activity.nativeTouchEvent(x, y, false);
                return true;
        }

        return super.onTouchEvent(event);
    }

    /**
     * Draw the game screen
     */
    private void drawGameScreen(Canvas canvas) {
        // Clear background
        canvas.drawColor(0xFF000000);

        // Draw each row
        for (int row = 0; row < SCREEN_LINES; row++) {
            if (!activity.nativeIsRowDirty(row)) {
                continue; // Skip clean rows
            }

            int[] chars = activity.nativeGetScreenChars(row);
            int[] attrs = activity.nativeGetScreenAttrs(row);

            if (chars == null || attrs == null) {
                continue;
            }

            for (int col = 0; col < SCREEN_COLS && col < chars.length; col++) {
                char ch = (char) chars[col];
                int attr = attrs[col];

                // Get color
                int color = activity.nativeGetColor(attr);
                textPaint.setColor(color);

                // Draw character
                float x = col * charWidth;
                float y = row * charHeight + charHeight * 0.8f;

                canvas.drawText(String.valueOf(ch), x, y, textPaint);
            }
        }

        activity.nativeClearDirty();
    }

    /**
     * Draw virtual controls overlay
     */
    private void drawControls(Canvas canvas) {
        // D-Pad on left
        int dpadSize = screenHeight / 4;
        int dpadX = 20;
        int dpadY = screenHeight - dpadSize - 20;
        int btnSize = dpadSize / 3;

        // Draw D-Pad background
        buttonPaint.setColor(0x80404040);
        canvas.drawRect(dpadX, dpadY, dpadX + dpadSize, dpadY + dpadSize, buttonPaint);

        // Draw D-Pad buttons
        buttonPaint.setColor(0xC0606060);
        String[] dpadLabels = {"↖", "↑", "↗", "←", "·", "→", "↙", "↓", "↘"};

        for (int i = 0; i < 9; i++) {
            int bx = dpadX + (i % 3) * btnSize;
            int by = dpadY + (i / 3) * btnSize;

            canvas.drawRect(bx + 2, by + 2, bx + btnSize - 2, by + btnSize - 2, buttonPaint);
            canvas.drawText(dpadLabels[i],
                          bx + btnSize / 2,
                          by + btnSize / 2 + 10,
                          buttonTextPaint);
        }

        // Action buttons on right
        int actionSize = screenHeight / 6;
        int actionX = screenWidth - actionSize * 2 - 20;
        int actionY = screenHeight - actionSize * 2 - 40;

        // Draw action buttons in diamond pattern
        buttonPaint.setColor(0xC0404080);

        // Y button (top)
        drawButton(canvas, actionX + actionSize / 2, actionY, actionSize, "Inv");

        // X button (left)
        drawButton(canvas, actionX, actionY + actionSize / 2, actionSize, "Look");

        // B button (right)
        drawButton(canvas, actionX + actionSize, actionY + actionSize / 2, actionSize, "Drop");

        // A button (bottom)
        drawButton(canvas, actionX + actionSize / 2, actionY + actionSize, actionSize, "Get");

        // Top bar buttons
        int topBtnW = screenWidth / 8;
        int topBtnH = 60;
        int topY = 10;

        buttonPaint.setColor(0x80505050);

        drawButton(canvas, 10, topY, topBtnW, topBtnH, "Map");
        drawButton(canvas, 20 + topBtnW, topY, topBtnW, topBtnH, "Char");
        drawButton(canvas, 30 + topBtnW * 2, topY, topBtnW, topBtnH, "Magic");
        drawButton(canvas, screenWidth - topBtnW - 10, topY, topBtnW, topBtnH, "Menu");
    }

    private void drawButton(Canvas canvas, int x, int y, int size, String label) {
        canvas.drawCircle(x + size / 2, y + size / 2, size / 2 - 4, buttonPaint);
        canvas.drawText(label, x + size / 2, y + size / 2 + 10, buttonTextPaint);
    }

    private void drawButton(Canvas canvas, int x, int y, int w, int h, String label) {
        canvas.drawRoundRect(x, y, x + w, y + h, 10, 10, buttonPaint);
        canvas.drawText(label, x + w / 2, y + h / 2 + 10, buttonTextPaint);
    }

    /**
     * Rendering thread
     */
    private class RenderThread extends Thread {
        private SurfaceHolder surfaceHolder;
        private boolean running = false;

        public RenderThread(SurfaceHolder holder) {
            this.surfaceHolder = holder;
        }

        public void setRunning(boolean running) {
            this.running = running;
        }

        @Override
        public void run() {
            while (running) {
                Canvas canvas = null;
                try {
                    canvas = surfaceHolder.lockCanvas();
                    if (canvas != null) {
                        synchronized (surfaceHolder) {
                            // Draw game screen
                            drawGameScreen(canvas);

                            // Draw controls overlay
                            drawControls(canvas);
                        }
                    }
                } finally {
                    if (canvas != null) {
                        surfaceHolder.unlockCanvasAndPost(canvas);
                    }
                }

                // Sleep to maintain ~30 FPS
                try {
                    Thread.sleep(33);
                } catch (InterruptedException e) {
                    running = false;
                }
            }
        }
    }

    /**
     * Game logic thread
     */
    private class GameThread extends Thread {
        @Override
        public void run() {
            Log.i(TAG, "Game thread starting");
            activity.nativeStartGame();
            Log.i(TAG, "Game thread ended");
        }
    }
}
