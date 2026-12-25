package game.gridlock02;

import android.app.Activity;
import android.content.Intent;
import android.os.Bundle;
import android.os.SystemClock;
import java.io.File;

/** Ends the old game, waits until it is gone and starts a new one. */
public class AgainActivity extends Activity {
    @Override
    protected void onCreate(Bundle state) {
        super.onCreate(state);
        final int old = getIntent().getIntExtra("old", 0);
        if (old > 0) {
            android.os.Process.killProcess(old);
            for (int i = 0; i < 100 && new File("/proc/" + old).exists(); i++) SystemClock.sleep(20);
        }
        startActivity(new Intent(this, GameActivity.class).addFlags(Intent.FLAG_ACTIVITY_NEW_TASK | Intent.FLAG_ACTIVITY_CLEAR_TASK));
        finishAndRemoveTask();
    }

    @Override
    protected void onDestroy() {
        super.onDestroy();
        System.exit(0);
    }
}
