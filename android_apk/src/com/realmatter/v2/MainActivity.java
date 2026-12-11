package com.realmatter.v2;

import android.app.Activity;
import android.os.Bundle;
import android.widget.TextView;

public class MainActivity extends Activity {
    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        TextView tv = new TextView(this);
        tv.setText("REALMATTER v2.0.0 - Simple APK Test Build\nFull Game + GUI target at v5.0.0");
        setContentView(tv);
    }
}
