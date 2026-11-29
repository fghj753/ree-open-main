package com.br.reev3;

import android.app.Activity;
import android.opengl.GLSurfaceView;
import android.os.Bundle;
import android.util.Log;
import android.view.MotionEvent;
import android.widget.FrameLayout;

import javax.microedition.khronos.egl.EGLConfig;
import javax.microedition.khronos.opengles.GL10;

public class MenuPreviewActivity extends Activity {
    private static final String TAG = "MenuPreview";
    private GLSurfaceView glView;
    private MenuRenderer renderer;

    static {
        System.loadLibrary("holisory");
    }

    private native void nativeInit(int width, int height);
    private native void nativeRender();
    private native void nativeTouch(int action, float x, float y);
    private native void nativeSetMenuOpen(boolean open);

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        
        FrameLayout layout = new FrameLayout(this);
        glView = new GLSurfaceView(this);
        glView.setEGLContextClientVersion(2);
        glView.setZOrderOnTop(true);
        glView.getHolder().setFormat(android.graphics.PixelFormat.TRANSLUCENT);
        
        renderer = new MenuRenderer();
        glView.setRenderer(renderer);
        glView.setRenderMode(GLSurfaceView.RENDERMODE_CONTINUOUSLY);
        
        layout.addView(glView);
        setContentView(layout);
        
        nativeSetMenuOpen(true);
    }

    @Override
    public boolean onTouchEvent(MotionEvent event) {
        float x = event.getX();
        float y = event.getY();
        int action = event.getActionMasked();
        if (action == MotionEvent.ACTION_DOWN) action = 0;
        else if (action == MotionEvent.ACTION_MOVE) action = 2;
        else if (action == MotionEvent.ACTION_UP) action = 1;
        nativeTouch(action, x, y);
        return true;
    }

    @Override
    protected void onResume() {
        super.onResume();
        glView.onResume();
    }

    @Override
    protected void onPause() {
        super.onPause();
        glView.onPause();
    }

    private class MenuRenderer implements GLSurfaceView.Renderer {
        @Override
        public void onSurfaceCreated(GL10 gl, EGLConfig config) {
            Log.i(TAG, "onSurfaceCreated");
        }

        @Override
        public void onSurfaceChanged(GL10 gl, int width, int height) {
            Log.i(TAG, "onSurfaceChanged: " + width + "x" + height);
            nativeInit(width, height);
        }

        @Override
        public void onDrawFrame(GL10 gl) {
            nativeRender();
        }
    }
}