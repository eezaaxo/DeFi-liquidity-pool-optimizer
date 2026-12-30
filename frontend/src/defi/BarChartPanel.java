package defi;

import javax.swing.*;
import java.awt.*;
import java.util.Locale;

/** Draws pairs of bars: data structure time against naive time. */
public class BarChartPanel extends JPanel {
    private String[] labels = new String[0];
    private double[] structure = new double[0];
    private double[] naive = new double[0];

    public BarChartPanel() {
        setPreferredSize(new Dimension(600, 260));
        setBackground(Color.WHITE);
    }

    public void setData(String[] labels, double[] structure, double[] naive) {
        this.labels = labels;
        this.structure = structure;
        this.naive = naive;
        repaint();
    }

    @Override
    protected void paintComponent(Graphics g0) {
        super.paintComponent(g0);
        Graphics2D g = (Graphics2D) g0.create();
        g.setRenderingHint(RenderingHints.KEY_ANTIALIASING, RenderingHints.VALUE_ANTIALIAS_ON);
        int w = getWidth(), h = getHeight();
        g.setFont(getFont().deriveFont(12f));
        if (labels.length == 0) {
            g.setColor(Color.GRAY);
            g.drawString("Click Run to start the speed test.", 30, h / 2);
            g.dispose();
            return;
        }
        double max = 1e-9;
        for (int i = 0; i < labels.length; i++) max = Math.max(max, Math.max(structure[i], naive[i]));

        Color cStruct = new Color(0x2a9d8f), cNaive = new Color(0xc8601a);
        g.setColor(cStruct); g.fillRect(30, 12, 12, 12);
        g.setColor(Color.DARK_GRAY); g.drawString("Data structure", 48, 23);
        g.setColor(cNaive); g.fillRect(160, 12, 12, 12);
        g.setColor(Color.DARK_GRAY); g.drawString("Naive loop / full sort", 178, 23);

        int top = 50, bottom = 46, left = 30, right = 30;
        int ph = h - top - bottom;
        int groupW = (w - left - right) / labels.length;
        int barW = Math.min(70, groupW / 3);
        for (int i = 0; i < labels.length; i++) {
            int gx = left + i * groupW + (groupW - 2 * barW - 10) / 2;
            int hs = (int) Math.max(2, ph * structure[i] / max);
            int hn = (int) Math.max(2, ph * naive[i] / max);
            g.setColor(cStruct); g.fillRoundRect(gx, top + ph - hs, barW, hs, 8, 8);
            g.setColor(cNaive);  g.fillRoundRect(gx + barW + 10, top + ph - hn, barW, hn, 8, 8);
            g.setColor(Color.DARK_GRAY);
            g.drawString(String.format(Locale.US, "%.3f ms", structure[i]), gx - 4, top + ph - hs - 4);
            g.drawString(String.format(Locale.US, "%.1f ms", naive[i]), gx + barW + 6, top + ph - hn - 4);
            String speed = String.format(Locale.US, "%s  (%.0fx faster)", labels[i],
                    naive[i] / Math.max(structure[i], 1e-9));
            g.drawString(speed, left + i * groupW + 4, h - 16);
        }
        g.setColor(Color.GRAY);
        g.drawLine(left, top + ph, w - right, top + ph);
        g.dispose();
    }
}
