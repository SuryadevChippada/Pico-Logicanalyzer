using Avalonia.Controls;
using Avalonia.Interactivity;
using Avalonia.Layout;
using LogicAnalyzer.Extensions;
using SharedDriver;
using System;
using System.Collections.Generic;
using System.IO;
using System.Linq;
using System.Threading.Tasks;

namespace LogicAnalyzer.Dialogs
{
    /// <summary>
    /// Device configuration (direction + logic level per bank) and basic pattern playback.
    /// </summary>
    public partial class SignalOutputDialog : Window
    {
        static readonly string[] directions = { "Capture (input)", "Drive (output)" };
        static readonly string[] sources = { "All zero", "All one", "Alternating bits", "VCD file" };
        const int SourceVcd = 3;

        readonly AnalyzerDriverBase driver;
        readonly ComboBox[] dirBoxes;
        readonly NumericUpDown[] mvBoxes;
        readonly List<NumericUpDown> mapBoxes = new List<NumericUpDown>();
        VcdFile? vcd;

        public SignalOutputDialog() : this(null!) { } //designer

        public SignalOutputDialog(AnalyzerDriverBase Driver)
        {
            InitializeComponent();
            driver = Driver;

            dirBoxes = new[] { cbDir1, cbDir2, cbDir3 };
            mvBoxes = new[] { nudMv1, nudMv2, nudMv3 };

            foreach (var cb in dirBoxes)
            {
                cb.ItemsSource = directions;
                cb.SelectedIndex = 0;
            }

            cbSource.ItemsSource = sources;
            cbSource.SelectedIndex = 2;
            cbSource.SelectionChanged += (s, e) => UpdateSourceUi();

            btnApply.Click += BtnApply_Click;
            btnRefresh.Click += async (s, e) => await RefreshStatus();
            btnBrowse.Click += BtnBrowse_Click;
            btnStart.Click += BtnStart_Click;
            btnStop.Click += BtnStop_Click;
            btnClose.Click += (s, e) => Close();

            UpdateSourceUi();
        }

        protected override async void OnOpened(EventArgs e)
        {
            base.OnOpened(e);
            this.FixStartupPosition();

            var status = await RefreshStatus();
            if (status == null)
                return;

            //Start from the device's current configuration
            for (int bank = 0; bank < BankStatus.BankCount; bank++)
            {
                dirBoxes[bank].SelectedIndex = (status.OutputMask & (1 << bank)) != 0 ? 1 : 0;
                if (status.Millivolts[bank] >= BankStatus.MinMillivolts)
                    mvBoxes[bank].Value = status.Millivolts[bank];
            }
        }

        async Task<BankStatus?> RefreshStatus()
        {
            var status = await Task.Run(() => driver.GetBankStatus());

            if (status == null)
            {
                lblStatus.Text = "Status: no answer from the device.";
                return null;
            }

            string Banks(Func<int, string> f) => string.Join(", ", Enumerable.Range(0, BankStatus.BankCount).Select(f));

            lblStatus.Text =
                $"Status: directions {Banks(b => (status.OutputMask & (1 << b)) != 0 ? "out" : "in")} | " +
                $"levels {Banks(b => status.Millivolts[b] == 0 ? "not set" : $"{status.Millivolts[b]} mV")} | " +
                $"I/O expander {(status.ExpanderPresent ? "ok" : "missing")}, DAC {(status.DacPresent ? "ok" : "missing")} | " +
                $"output {(status.SignalRunning ? "running" : "stopped")}";

            return status;
        }

        byte SelectedOutputMask()
        {
            byte mask = 0;
            for (int bank = 0; bank < BankStatus.BankCount; bank++)
                if (dirBoxes[bank].SelectedIndex == 1)
                    mask |= (byte)(1 << bank);
            return mask;
        }

        static string Describe(DeviceCommandResult result)
        {
            switch (result)
            {
                case DeviceCommandResult.BadParams: return "the device rejected the parameters";
                case DeviceCommandResult.NoDevice: return "the I2C expander or DAC does not answer (board without I2C breakout?)";
                case DeviceCommandResult.Unsupported: return "not supported by this device / firmware";
                case DeviceCommandResult.Busy: return "the device is busy (capture running?)";
                case DeviceCommandResult.NoOutputBank: return "no bank is configured as output";
                default: return "communication error";
            }
        }

        private async void BtnApply_Click(object? sender, RoutedEventArgs e)
        {
            var mv = mvBoxes.Select(n => (ushort)(n.Value ?? 0)).ToArray();
            var mask = SelectedOutputMask();

            if (mask != 0 && !await this.ShowConfirm("Drive outputs",
                "The selected banks will drive their pins. Make sure the connected circuit does not drive the same lines. Continue?"))
                return;

            var res = await Task.Run(() => driver.SetBankVoltages(mv));
            //Voltages are optional (boards without DAC), directions are not
            string warning = res == DeviceCommandResult.Ok ? "" : $"Logic levels not applied: {Describe(res)}.";

            res = await Task.Run(() => driver.SetBankDirections(mask));

            if (res != DeviceCommandResult.Ok)
                await this.ShowError("Error", $"Directions not applied: {Describe(res)}. {warning}");
            else if (warning != "")
                await this.ShowInfo("Warning", warning);

            await RefreshStatus();
        }

        void UpdateSourceUi()
        {
            bool isVcd = cbSource.SelectedIndex == SourceVcd;
            btnBrowse.IsEnabled = isVcd;
            nudLength.IsEnabled = !isVcd;
            lblMapping.IsVisible = isVcd;
            pnlMapping.IsVisible = isVcd;
            lblSignalInfo.Text = isVcd
                ? (vcd == null ? "No file loaded." : $"{vcd.Signals.Count} signals, natural rate {vcd.GetNaturalFrequency():#,##0} Hz. Channel 0 = signal not used.")
                : "Pattern is applied to every channel of the banks set to Drive (bit N = channel N + 1).";
        }

        private async void BtnBrowse_Click(object? sender, RoutedEventArgs e)
        {
            var dialog = new OpenFileDialog
            {
                Title = "Import signal description",
                AllowMultiple = false,
                Filters =
                {
                    new FileDialogFilter { Name = "Value Change Dump", Extensions = { "vcd" } },
                    new FileDialogFilter { Name = "All files", Extensions = { "*" } }
                }
            };

            var files = await dialog.ShowAsync(this);
            if (files == null || files.Length == 0)
                return;

            try
            {
                vcd = VcdFile.Load(files[0]);
            }
            catch (Exception ex) when (ex is VcdException || ex is IOException)
            {
                vcd = null;
                await this.ShowError("Invalid file", ex.Message);
                UpdateSourceUi();
                return;
            }

            //Default mapping: signals in file order onto the first output channels
            int firstChannel = Enumerable.Range(0, BankStatus.BankCount).Where(b => dirBoxes[b].SelectedIndex == 1).Select(b => b * BankStatus.ChannelsPerBank).DefaultIfEmpty(0).First();

            pnlMapping.Children.Clear();
            mapBoxes.Clear();
            for (int buc = 0; buc < vcd.Signals.Count; buc++)
            {
                var row = new StackPanel { Orientation = Orientation.Horizontal, Margin = new Avalonia.Thickness(0, 2) };
                row.Children.Add(new TextBlock { Text = vcd.Signals[buc].Name, Width = 200, VerticalAlignment = VerticalAlignment.Center });
                var nud = new NumericUpDown { Minimum = 0, Maximum = 24, Width = 120, FormatString = "0", Value = firstChannel + buc < 24 ? firstChannel + buc + 1 : 0 };
                row.Children.Add(nud);
                mapBoxes.Add(nud);
                pnlMapping.Children.Add(row);
            }

            nudFrequency.Value = (decimal)Math.Min(vcd.GetNaturalFrequency(), (double)nudFrequency.Maximum);
            UpdateSourceUi();
        }

        uint[]? BuildSamples(out string? error)
        {
            error = null;
            uint mask = 0;
            for (int bank = 0; bank < BankStatus.BankCount; bank++)
                if (dirBoxes[bank].SelectedIndex == 1)
                    mask |= 0xFFu << (bank * BankStatus.ChannelsPerBank);

            int length = (int)(nudLength.Value ?? 1);

            switch (cbSource.SelectedIndex)
            {
                case 0:
                    return new uint[length];
                case 1:
                    return Enumerable.Repeat(mask, length).ToArray();
                case 2:
                    return Enumerable.Range(0, length).Select(i => (i % 2 == 0 ? 0x555555u : 0xAAAAAAu) & mask).ToArray();
                default:
                    if (vcd == null)
                    {
                        error = "Import a VCD file first.";
                        return null;
                    }
                    try
                    {
                        var map = mapBoxes.Select(n => (int)(n.Value ?? 0) - 1).ToArray();
                        return vcd.ToSamples(map, (double)(nudFrequency.Value ?? 1), BankStatus.MaxSignalSamples);
                    }
                    catch (VcdException ex)
                    {
                        error = ex.Message;
                        return null;
                    }
            }
        }

        private async void BtnStart_Click(object? sender, RoutedEventArgs e)
        {
            var samples = BuildSamples(out var error);
            if (samples == null)
            {
                await this.ShowError("Error", error ?? "Invalid pattern.");
                return;
            }

            uint frequency = (uint)(nudFrequency.Value ?? 1);
            ushort loops = (ushort)(nudLoops.Value ?? 1);

            btnStart.IsEnabled = false;
            try
            {
                var res = await Task.Run(() => driver.UploadSignal(samples));
                uint actual = 0;
                if (res == DeviceCommandResult.Ok)
                    res = await Task.Run(() => driver.StartSignal(frequency, samples.Length, loops, out actual));

                if (res != DeviceCommandResult.Ok)
                    await this.ShowError("Error", $"Signal output not started: {Describe(res)}.");
                else
                    lblSignalInfo.Text = $"Playing {samples.Length} samples at {actual:#,##0} Hz" + (actual != frequency ? $" (closest to {frequency:#,##0} Hz)" : "") + ".";
            }
            finally
            {
                btnStart.IsEnabled = true;
            }

            await RefreshStatus();
        }

        private async void BtnStop_Click(object? sender, RoutedEventArgs e)
        {
            var res = await Task.Run(() => driver.StopSignal());
            if (res != DeviceCommandResult.Ok)
                await this.ShowError("Error", $"Cannot stop the output: {Describe(res)}.");
            await RefreshStatus();
        }
    }
}
