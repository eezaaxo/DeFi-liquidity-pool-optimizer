package defi;

import javax.swing.*;
import javax.swing.table.DefaultTableCellRenderer;
import javax.swing.table.DefaultTableModel;
import java.awt.*;
import java.time.LocalTime;
import java.time.format.DateTimeFormatter;
import java.util.Locale;

/**
 * GUIController: the Swing window. It only shows data and reads clicks.
 * All calculations are done by the C++ engine through NativeBridge (JNI).
 */
public class GUIController extends JFrame {
    private final JComboBox<String> riskBox =
            new JComboBox<>(new String[]{"Conservative", "Balanced", "Aggressive"});
    private final JSpinner topK = new JSpinner(new SpinnerNumberModel(10, 1, 20, 1));
    private final JCheckBox autoRefresh = new JCheckBox("Auto-refresh every 3 s");
    private final JLabel status = new JLabel(" ");
    private final DefaultTableModel rankingModel = new DefaultTableModel(
            new String[]{"Rank", "Pool", "Score", "APR %", "Volatility %", "TVL ($M)", "Fee %"}, 0) {
        @Override public boolean isCellEditable(int r, int c) { return false; }
    };
    private final Timer timer = new Timer(3000, e -> onRefreshClick());

    // window query tab
    private final JComboBox<String> poolBox = new JComboBox<>();
    private final JSpinner hours = new JSpinner(new SpinnerNumberModel(24, 1, 500, 1));
    private final JComboBox<String> metricBox = new JComboBox<>(new String[]{"Fees ($)", "Price", "Volume ($)"});
    private final JLabel lblBuckets = new JLabel("-"), lblFees = new JLabel("-"), lblVolume = new JLabel("-"),
            lblHigh = new JLabel("-"), lblLow = new JLabel("-");
    private final LineChartPanel chart = new LineChartPanel();
    private int[] poolIds = new int[0];

    // route tab
    private final JComboBox<String> fromBox = new JComboBox<>();
    private final JComboBox<String> toBox = new JComboBox<>();
    private final JTextArea routeOut = new JTextArea(8, 40);

    // performance tab
    private final JSpinner benchN = new JSpinner(new SpinnerNumberModel(100000, 1000, 200000, 10000));
    private final BarChartPanel bars = new BarChartPanel();
    private final JButton runBench = new JButton("Run speed test");

    private static final Color NAVY = new Color(0x14213d), TEAL = new Color(0x2a9d8f),
            ORANGE = new Color(0xc8601a), BG = new Color(0xf3f5fa), STRIPE = new Color(0xeaf4f3),
            RED = new Color(0xc0392b), GREEN = new Color(0x1e7d4f);

    /** Colours and fonts for the whole window. Call before creating it. */
    public static void applyTheme() {
        try { UIManager.setLookAndFeel(UIManager.getCrossPlatformLookAndFeelClassName()); }
        catch (Exception ignored) { }
        Font f = new Font("Segoe UI", Font.PLAIN, 14);
        for (String k : new String[]{"Label", "Button", "ComboBox", "CheckBox", "Spinner", "Table",
                "TableHeader", "TabbedPane", "TitledBorder", "FormattedTextField"})
            UIManager.put(k + ".font", f);
        UIManager.put("Panel.background", BG);
        UIManager.put("CheckBox.background", BG);
        UIManager.put("ComboBox.background", Color.WHITE);
        UIManager.put("TabbedPane.contentBorderInsets", new Insets(2, 0, 0, 0));
    }

    private static JButton style(JButton b) {
        b.setUI(new javax.swing.plaf.basic.BasicButtonUI());
        b.setBackground(TEAL);
        b.setForeground(Color.WHITE);
        b.setOpaque(true);
        b.setBorder(BorderFactory.createEmptyBorder(7, 18, 7, 18));
        b.setCursor(Cursor.getPredefinedCursor(Cursor.HAND_CURSOR));
        return b;
    }

    private static JPanel header() {
        JPanel h = new JPanel(new GridLayout(2, 1));
        h.setBackground(NAVY);
        h.setBorder(BorderFactory.createEmptyBorder(12, 16, 12, 16));
        JLabel title = new JLabel("DeFi Liquidity Pool Optimizer");
        title.setFont(new Font("Segoe UI", Font.BOLD, 22));
        title.setForeground(Color.WHITE);
        JLabel sub = new JLabel("Segment tree, heap and graph in C++, shown with Java Swing");
        sub.setForeground(new Color(0x8fd6cc));
        h.add(title);
        h.add(sub);
        return h;
    }

    private static DefaultTableCellRenderer cells() {
        return new DefaultTableCellRenderer() {
            @Override public Component getTableCellRendererComponent(JTable t, Object v, boolean sel,
                    boolean focus, int row, int col) {
                super.getTableCellRendererComponent(t, v, sel, false, row, col);
                setHorizontalAlignment(col == 1 ? LEFT : RIGHT);
                setBorder(BorderFactory.createEmptyBorder(0, 10, 0, 10));
                setBackground(sel ? new Color(0xbfe3de) : row % 2 == 0 ? Color.WHITE : STRIPE);
                setForeground(NAVY);
                if (col == 2 || col == 3) {
                    setForeground(GREEN);
                    setFont(getFont().deriveFont(Font.BOLD));
                }
                if (col == 4) setForeground(Double.parseDouble(v.toString()) < 1.0 ? GREEN : RED);
                return this;
            }
        };
    }

    public GUIController() {
        super("DeFi Liquidity Pool Optimizer");
        setDefaultCloseOperation(EXIT_ON_CLOSE);
        JTabbedPane tabs = new JTabbedPane();
        tabs.addTab("Ranking", buildRankingTab());
        tabs.addTab("Window query", buildWindowTab());
        tabs.addTab("Routes", buildRouteTab());
        tabs.addTab("Performance", buildPerformanceTab());
        setLayout(new BorderLayout());
        tabs.setUI(new javax.swing.plaf.basic.BasicTabbedPaneUI());
        tabs.setBackground(new Color(0xdde3ee));
        Runnable paintTabs = () -> {
            for (int i = 0; i < tabs.getTabCount(); i++) {
                boolean on = i == tabs.getSelectedIndex();
                tabs.setBackgroundAt(i, on ? NAVY : new Color(0xdde3ee));
                tabs.setForegroundAt(i, on ? Color.WHITE : NAVY);
            }
        };
        tabs.addChangeListener(e -> paintTabs.run());
        paintTabs.run();
        add(header(), BorderLayout.NORTH);
        add(tabs, BorderLayout.CENTER);
        JLabel disclaimer = new JLabel("  Educational tool. Data is simulated. Not financial advice.");
        disclaimer.setForeground(Color.GRAY);
        add(disclaimer, BorderLayout.SOUTH);
        setSize(940, 640);
        setLocationRelativeTo(null);
        loadLists();
    }

    // ------------------------------------------------------------------ ranking
    private JPanel buildRankingTab() {
        JPanel p = new JPanel(new BorderLayout(8, 8));
        p.setBorder(BorderFactory.createEmptyBorder(10, 10, 10, 10));
        JPanel top = new JPanel(new FlowLayout(FlowLayout.LEFT, 8, 0));
        JButton refresh = style(new JButton("Refresh"));
        refresh.addActionListener(e -> onRefreshClick());
        top.add(new JLabel("Risk profile:")); top.add(riskBox);
        top.add(new JLabel("Show top:"));     top.add(topK);
        top.add(refresh);
        top.add(autoRefresh);
        autoRefresh.addActionListener(e -> { if (autoRefresh.isSelected()) timer.start(); else timer.stop(); });
        p.add(top, BorderLayout.NORTH);

        JTable table = new JTable(rankingModel);
        table.setRowHeight(30);
        table.setShowGrid(false);
        table.setIntercellSpacing(new Dimension(0, 0));
        table.getTableHeader().setReorderingAllowed(false);
        DefaultTableCellRenderer head = new DefaultTableCellRenderer();
        head.setBackground(NAVY);
        head.setForeground(Color.WHITE);
        head.setHorizontalAlignment(SwingConstants.CENTER);
        head.setBorder(BorderFactory.createEmptyBorder(8, 6, 8, 6));
        table.getTableHeader().setDefaultRenderer(head);
        table.setAutoCreateRowSorter(false);
        table.setDefaultRenderer(Object.class, cells());
        p.add(new JScrollPane(table), BorderLayout.CENTER);
        p.add(status, BorderLayout.SOUTH);
        return p;
    }

    /** Called when the user clicks Refresh. */
    public void onRefreshClick() {
        try {
            int profile = riskBox.getSelectedIndex();
            int k = (Integer) topK.getValue();
            long t0 = System.nanoTime();
            String[] rows = NativeBridge.nativeRefresh(k, profile);   // JNI call into C++
            double ms = (System.nanoTime() - t0) / 1e6;
            showRanking(rows);
            status.setText(String.format(Locale.US, " Updated %s. C++ refresh took %.2f ms. Source: %s.",
                    LocalTime.now().format(DateTimeFormatter.ofPattern("HH:mm:ss")), ms,
                    NativeBridge.nativeFeedName()));
        } catch (RuntimeException ex) {
            status.setText(" Error: " + ex.getMessage());
        }
    }

    /** Fills the ranking table. */
    public void showRanking(String[] rows) {
        rankingModel.setRowCount(0);
        for (String row : rows) {
            String[] f = row.split("\\|");
            rankingModel.addRow(new Object[]{
                    f[0], f[2],
                    String.format(Locale.US, "%.3f", Double.parseDouble(f[3])),
                    String.format(Locale.US, "%.1f", Double.parseDouble(f[4]) * 100),
                    String.format(Locale.US, "%.2f", Double.parseDouble(f[5]) * 100),
                    String.format(Locale.US, "%.1f", Double.parseDouble(f[6]) / 1e6),
                    String.format(Locale.US, "%.2f", Double.parseDouble(f[7]) * 100)});
        }
    }

    // ------------------------------------------------------------------ window query
    private JPanel buildWindowTab() {
        JPanel p = new JPanel(new BorderLayout(8, 8));
        p.setBorder(BorderFactory.createEmptyBorder(10, 10, 10, 10));
        JPanel top = new JPanel(new FlowLayout(FlowLayout.LEFT, 8, 0));
        JButton query = style(new JButton("Query"));
        query.addActionListener(e -> onQueryClick());
        top.add(new JLabel("Pool:")); top.add(poolBox);
        top.add(new JLabel("Last (hours):")); top.add(hours);
        top.add(new JLabel("Chart:")); top.add(metricBox);
        top.add(query);
        p.add(top, BorderLayout.NORTH);

        JPanel stats = new JPanel(new GridLayout(5, 2, 6, 4));
        stats.setBorder(BorderFactory.createTitledBorder("Segment tree answer"));
        stats.add(new JLabel("Hours used:"));   stats.add(lblBuckets);
        stats.add(new JLabel("Total fees:"));   stats.add(lblFees);
        stats.add(new JLabel("Total volume:")); stats.add(lblVolume);
        stats.add(new JLabel("Highest price:")); stats.add(lblHigh);
        stats.add(new JLabel("Lowest price:")); stats.add(lblLow);
        JPanel statsHolder = new JPanel(new BorderLayout());
        statsHolder.add(stats, BorderLayout.NORTH);
        stats.setPreferredSize(new Dimension(250, 190));
        stats.setBackground(Color.WHITE);
        for (JLabel l : new JLabel[]{lblBuckets, lblFees, lblVolume, lblHigh, lblLow}) {
            l.setForeground(TEAL);
            l.setFont(new Font("Segoe UI", Font.BOLD, 16));
        }
        JPanel center = new JPanel(new BorderLayout(8, 8));
        center.add(statsHolder, BorderLayout.WEST);
        center.add(chart, BorderLayout.CENTER);
        p.add(center, BorderLayout.CENTER);
        return p;
    }

    private void onQueryClick() {
        if (poolIds.length == 0) return;
        try {
            int pool = poolIds[poolBox.getSelectedIndex()];
            int h = (Integer) hours.getValue();
            String[] f = NativeBridge.nativeQueryWindow(pool, h).split("\\|");
            lblBuckets.setText(f[0]);
            lblFees.setText(String.format(Locale.US, "$%,.0f", Double.parseDouble(f[1])));
            lblVolume.setText(String.format(Locale.US, "$%,.0f", Double.parseDouble(f[2])));
            lblHigh.setText(String.format(Locale.US, "%.4f", Double.parseDouble(f[3])));
            lblLow.setText(String.format(Locale.US, "%.4f", Double.parseDouble(f[4])));
            int metric = metricBox.getSelectedIndex() == 0 ? 0 : (metricBox.getSelectedIndex() == 1 ? 1 : 2);
            chart.setData(NativeBridge.nativeSeries(pool, h, metric),
                    poolBox.getSelectedItem() + ": " + metricBox.getSelectedItem() + ", last " + h + " hours");
        } catch (RuntimeException ex) {
            JOptionPane.showMessageDialog(this, ex.getMessage(), "Error", JOptionPane.ERROR_MESSAGE);
        }
    }

    // ------------------------------------------------------------------ routes
    private JPanel buildRouteTab() {
        JPanel p = new JPanel(new BorderLayout(8, 8));
        p.setBorder(BorderFactory.createEmptyBorder(10, 10, 10, 10));
        JPanel top = new JPanel(new FlowLayout(FlowLayout.LEFT, 8, 0));
        JButton find = style(new JButton("Find routes"));
        find.addActionListener(e -> onRouteClick());
        top.add(new JLabel("From:")); top.add(fromBox);
        top.add(new JLabel("To:"));   top.add(toBox);
        top.add(find);
        p.add(top, BorderLayout.NORTH);
        routeOut.setEditable(false);
        routeOut.setBackground(NAVY);
        routeOut.setForeground(new Color(0xd9f5f0));
        routeOut.setMargin(new Insets(16, 18, 16, 18));
        routeOut.setFont(new Font(Font.MONOSPACED, Font.PLAIN, 14));
        routeOut.setText("Choose two tokens and click Find routes.\n\n"
                + "Fewest swaps uses BFS. Lowest fee uses Dijkstra's algorithm.");
        p.add(new JScrollPane(routeOut), BorderLayout.CENTER);
        return p;
    }

    private void onRouteClick() {
        try {
            String a = (String) fromBox.getSelectedItem(), b = (String) toBox.getSelectedItem();
            String[] r = NativeBridge.nativeRoute(a, b);
            routeOut.setText("Route from " + a + " to " + b + "\n\n"
                    + "Fewest swaps (BFS):\n  " + describe(r[0]) + "\n\n"
                    + "Lowest total fee (Dijkstra):\n  " + describe(r[1]) + "\n\n"
                    + "Total fee is the sum of the pool fees (estimate, trade size not modelled).");
        } catch (RuntimeException ex) {
            routeOut.setText("Error: " + ex.getMessage());
        }
    }

    private static String describe(String route) {
        if (route.equals("none")) return "no route found";
        String[] f = route.split("\\|");
        int hops = Integer.parseInt(f[1]);
        return f[0].replace(">", " -> ") + String.format(Locale.US, "   (%d swap%s, total fee %.2f%%)",
                hops, hops == 1 ? "" : "s", Double.parseDouble(f[2]) * 100);
    }

    // ------------------------------------------------------------------ performance
    private JPanel buildPerformanceTab() {
        JPanel p = new JPanel(new BorderLayout(8, 8));
        p.setBorder(BorderFactory.createEmptyBorder(10, 10, 10, 10));
        JPanel top = new JPanel(new FlowLayout(FlowLayout.LEFT, 8, 0));
        style(runBench);
        runBench.addActionListener(e -> onBenchClick());
        top.add(new JLabel("Data size n:")); top.add(benchN);
        top.add(runBench);
        p.add(top, BorderLayout.NORTH);
        p.add(bars, BorderLayout.CENTER);
        p.add(new JLabel("Segment tree against a simple loop, and heap update against re-sorting the whole list."),
                BorderLayout.SOUTH);
        return p;
    }

    private void onBenchClick() {
        runBench.setEnabled(false);
        runBench.setText("Running...");
        final int n = (Integer) benchN.getValue();
        new SwingWorker<String[], Void>() {
            @Override protected String[] doInBackground() { return NativeBridge.nativeBenchmark(n); }
            @Override protected void done() {
                try {
                    String[] rows = get();
                    String[] labels = new String[rows.length];
                    double[] s = new double[rows.length], v = new double[rows.length];
                    for (int i = 0; i < rows.length; i++) {
                        String[] f = rows[i].split("\\|");
                        labels[i] = f[0]; s[i] = Double.parseDouble(f[1]); v[i] = Double.parseDouble(f[2]);
                    }
                    bars.setData(labels, s, v);
                } catch (Exception ex) {
                    JOptionPane.showMessageDialog(GUIController.this, ex.getMessage(), "Error", JOptionPane.ERROR_MESSAGE);
                } finally {
                    runBench.setEnabled(true);
                    runBench.setText("Run speed test");
                }
            }
        }.execute();
    }

    // ------------------------------------------------------------------ setup
    private void loadLists() {
        String[] pools = NativeBridge.nativePools();
        poolIds = new int[pools.length];
        for (int i = 0; i < pools.length; i++) {
            String[] f = pools[i].split("\\|");
            poolIds[i] = Integer.parseInt(f[0]);
            poolBox.addItem(f[1]);
        }
        for (String t : NativeBridge.nativeTokens()) { fromBox.addItem(t); toBox.addItem(t); }
        if (toBox.getItemCount() > 1) toBox.setSelectedIndex(1);
    }
}
