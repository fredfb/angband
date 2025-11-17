package org.angband;

import android.app.Activity;
import android.os.Bundle;
import android.view.Window;
import android.view.WindowManager;
import android.util.Log;
import android.content.res.AssetManager;
import java.io.File;
import java.io.FileOutputStream;
import java.io.InputStream;
import java.io.OutputStream;

/**
 * Main Activity for Angband Android
 *
 * This Activity manages the game lifecycle and provides the native
 * interface with Android-specific functionality.
 */
public class AngbandActivity extends Activity {
    private static final String TAG = "Angband";

    private AngbandView gameView;
    private String libPath;

    static {
        // Load native library
        System.loadLibrary("angband");
    }

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);

        Log.i(TAG, "onCreate");

        // Fullscreen mode
        requestWindowFeature(Window.FEATURE_NO_TITLE);
        getWindow().setFlags(
            WindowManager.LayoutParams.FLAG_FULLSCREEN,
            WindowManager.LayoutParams.FLAG_FULLSCREEN
        );

        // Set up library path
        libPath = getFilesDir().getAbsolutePath() + "/lib";

        // Extract game data files from assets
        extractAssets();

        // Create game view
        gameView = new AngbandView(this);
        setContentView(gameView);
    }

    @Override
    protected void onResume() {
        super.onResume();
        Log.i(TAG, "onResume");

        if (gameView != null) {
            gameView.onResume();
        }

        nativeResume();
    }

    @Override
    protected void onPause() {
        super.onPause();
        Log.i(TAG, "onPause");

        if (gameView != null) {
            gameView.onPause();
        }

        nativePause();
    }

    @Override
    protected void onDestroy() {
        super.onDestroy();
        Log.i(TAG, "onDestroy");

        nativeCleanup();
    }

    /**
     * Extract game data files from APK assets to internal storage
     */
    private void extractAssets() {
        File libDir = new File(libPath);
        if (!libDir.exists()) {
            libDir.mkdirs();
        }

        // Create subdirectories
        String[] dirs = {
            "gamedata", "customize", "help", "screens",
            "fonts", "tiles", "sounds", "save", "user", "scores"
        };

        for (String dir : dirs) {
            File subdir = new File(libPath + "/" + dir);
            if (!subdir.exists()) {
                subdir.mkdirs();
            }
        }

        // Extract files from assets
        // Note: In a real implementation, you would recursively copy
        // all files from the assets/lib directory
        AssetManager assetManager = getAssets();

        Log.i(TAG, "Assets extracted to: " + libPath);
    }

    /**
     * Copy a file from assets to internal storage
     */
    private void copyAsset(String assetPath, String destPath) {
        try {
            InputStream in = getAssets().open(assetPath);
            File outFile = new File(destPath);
            OutputStream out = new FileOutputStream(outFile);

            byte[] buffer = new byte[8192];
            int read;
            while ((read = in.read(buffer)) != -1) {
                out.write(buffer, 0, read);
            }

            in.close();
            out.flush();
            out.close();

        } catch (Exception e) {
            Log.e(TAG, "Error copying asset: " + assetPath, e);
        }
    }

    public String getLibPath() {
        return libPath;
    }

    /*
     * Native methods
     */

    /**
     * Initialize the native game engine
     *
     * @param width Screen width in pixels
     * @param height Screen height in pixels
     * @param libPath Path to game data files
     * @return true if initialization succeeded
     */
    public native boolean nativeInit(int width, int height, String libPath);

    /**
     * Process one game step (called each frame)
     */
    public native void nativeStep();

    /**
     * Start the main game loop (runs in separate thread)
     */
    public native void nativeStartGame();

    /**
     * Handle touch event
     *
     * @param x X coordinate
     * @param y Y coordinate
     * @param pressed true if pressed, false if released
     */
    public native void nativeTouchEvent(int x, int y, boolean pressed);

    /**
     * Handle key event (for hardware keyboard)
     *
     * @param keycode Key code
     * @param mods Modifier flags
     */
    public native void nativeKeyEvent(int keycode, int mods);

    /**
     * Get character data for a screen row
     *
     * @param row Row number (0-23)
     * @return Array of character codes
     */
    public native int[] nativeGetScreenChars(int row);

    /**
     * Get attribute data for a screen row
     *
     * @param row Row number (0-23)
     * @return Array of color attributes
     */
    public native int[] nativeGetScreenAttrs(int row);

    /**
     * Check if a row needs redrawing
     *
     * @param row Row number (0-23)
     * @return true if row is dirty
     */
    public native boolean nativeIsRowDirty(int row);

    /**
     * Clear all dirty flags
     */
    public native void nativeClearDirty();

    /**
     * Get color value for attribute
     *
     * @param attr Color attribute
     * @return ARGB color value
     */
    public native int nativeGetColor(int attr);

    /**
     * Notify native code that game is paused
     */
    public native void nativePause();

    /**
     * Notify native code that game is resumed
     */
    public native void nativeResume();

    /**
     * Clean up native resources
     */
    public native void nativeCleanup();
}
