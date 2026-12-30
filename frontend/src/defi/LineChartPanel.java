package defi;

import javax.swing.*;
import java.awt.*;
import java.awt.geom.Path2D;
import java.util.Locale;

/** Draws a simple line chart. */
public class LineChartPanel extends JPanel {
    private double[] data = new double[0];
    private String title = "";

    public LineChartPanel() {
        setPreferredSize(new Dimension(600, 260));
        setBackground(Color.WHITE);
    }

    public void setData(double[] values, String chartTitle) {
        this.data = values == null ? new double[0] : values;
        this.title = chartTitle == null ? "" : chartTitle;
        repaint();
    }

    @Override
    protected void paintComponent(Graphics g0) {
        super.paintComponent(g0);
        Graphics2D g = (Graphics2D) g0.create();
        g.setRenderingHint(RenderingHints.KEY_ANTIALIASING, RenderingHints.VALUE_ANTIALIAS_ON);
        int w = getWidth(), h = getHeight();
        int left = 70, right = 20, top = 34, bottom = 30;
        g.setColor(new Color(0x14213d));
        g.setFont(getFont().deriveFont(Font.BOLD, 14f));
        g.drawString(title, left, 20);
        g.setFont(getFont().deriveFont(11f));

        if (data.length < 2) {
            g.setColor(Color.GRAY);
            g.drawString("No data. Click Query first.", left, h / 2);
            g.dispose();
            return;
        }
        double min = Double.MAX_VALUE, max = -Double.MAX_VALUE;
        for (double d : data) { min = Math.min(min, d); max = Math.max(max, d); }
        if (max - min < 1e-12) { max = min + 1; }
        double pad = (max - min) * 0.08;
        min -= pad; max += pad;

        int pw = w - left - right, ph = h - top - bottom;
        g.setColor(new Color(0xdddddd));
        for (int i = 0; i <= 4; i++) {
            int y = top + ph * i / 4;
            g.drawLine(left, y, left + pw, y);
            double v = max - (max - min) * i / 4;
            g.setColor(Color.DARK_GRAY);
            g.drawString(format(v), 6, y + 4);
            g.setColor(new Color(0xdddddd));
        }
        g.setColor(Color.DARK_GRAY);
        g.drawString("oldest", left, h - 10);
        g.drawString("newest", left + pw - 34, h - 10);

        Path2D path = new Path2D.Double();
        for (int i = 0; i < data.length; i++) {
            double x = left + pw * (double) i / (data.length - 1);
            double y = top + ph * (max - data[i]) / (max - min);
            if (i == 0) path.moveTo(x, y); else path.lineTo(x, y);
        }
        Path2D area = (Path2D) path.clone();
        area.lineTo(left + pw, top + ph);
        area.lineTo(left, top + ph);
        area.closePath();
        g.setColor(new Color(42, 157, 143, 50));
        g.fill(area);
        g.setStroke(new BasicStroke(2.5f));
        g.setColor(new Color(0x2a9d8f));
        g.draw(path);
        g.dispose();
    }

    private static String format(double v) {
        double a = Math.abs(v);
        if (a >= 1e6) return String.format(Locale.US, "%.2fM", v / 1e6);
        if (a >= 1e3) return String.format(Locale.US, "%.0f", v);
        if (a >= 10) return String.format(Locale.US, "%.1f", v);
        return String.format(Locale.US, "%.4f", v);
    }
}
