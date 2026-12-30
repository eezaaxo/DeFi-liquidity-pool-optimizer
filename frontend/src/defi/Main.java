package defi;

import javax.swing.*;

/** Starts the program: loads the C++ library, creates the engine and opens the window. */
public class Main {
    public static void main(String[] args) {
        try {
            NativeBridge.nativeInit();
        } catch (UnsatisfiedLinkError e) {
            JOptionPane.showMessageDialog(null,
                    "The C++ library could not be loaded.\n\n"
                  + "Run build.sh (Linux/Mac) or build.bat (Windows) first, then start with run.sh / run.bat.\n\n"
                  + e.getMessage(),
                    "DeFi Liquidity Pool Optimizer", JOptionPane.ERROR_MESSAGE);
            return;
        }
        SwingUtilities.invokeLater(() -> {
            GUIController.applyTheme();
            GUIController window = new GUIController();
            window.setVisible(true);
            window.onRefreshClick();      // show a ranking immediately
        });
    }
}
