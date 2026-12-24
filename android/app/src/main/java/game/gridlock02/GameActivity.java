package game.gridlock02;

import android.content.Intent;
import org.libsdl.app.SDLActivity;

/** The window of the game. SDL does the work; here is what the game needs besides. */
public class GameActivity extends SDLActivity {
    @Override
    protected String[] getLibraries() {
        return new String[] {"SDL3", "main"};
    }

    /** The game wants a deeper stack than the megabyte that a thread gets here. */
    @Override
    protected void main() {
        final Thread game = new Thread(null, super::main, "Game", 16L << 20);
        game.start();
        try {
            game.join();
        } catch (InterruptedException e) {
            Thread.currentThread().interrupt();
        }
    }

    /** The game keeps its city in memory that is only right once, so the process ends with the window. */
    @Override
    protected void onDestroy() {
        super.onDestroy();
        System.exit(0);
    }

    /** Called by the game, from its own thread: ends it and starts it again. See src/platform/restart.inc. */
    public void again() {
        startActivity(new Intent(this, AgainActivity.class)
                .putExtra("old", android.os.Process.myPid())
                .addFlags(Intent.FLAG_ACTIVITY_NEW_TASK | Intent.FLAG_ACTIVITY_MULTIPLE_TASK));
    }
}
