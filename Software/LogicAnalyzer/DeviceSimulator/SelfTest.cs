using System.Net;
using SharedDriver;

namespace DeviceSimulator
{
    /// <summary>
    /// Protocol test cases, run against the simulator through the real LogicAnalyzerDriver.
    /// The IDs (TC-xx) are referenced by docs/TEST_REPORT.md.
    /// </summary>
    static class SelfTest
    {
        static int failed;
        static int passed;

        static void Check(string id, string name, bool condition, string detail = "")
        {
            if (condition) passed++; else failed++;
            Console.WriteLine($"{(condition ? "PASS" : "FAIL")} {id} {name}{(condition || detail == "" ? "" : " -> " + detail)}");
        }

        static LogicAnalyzerDriver Connect(bool i2c)
        {
            var listener = Program.Start(0, i2c);
            return new LogicAnalyzerDriver($"127.0.0.1:{((IPEndPoint)listener.LocalEndpoint).Port}");
        }

        static bool Capture(LogicAnalyzerDriver drv, int[] channels, out CaptureSession session, out CaptureError error)
        {
            session = new CaptureSession
            {
                Frequency = 1000000,
                PreTriggerSamples = 100,
                PostTriggerSamples = 1000,
                TriggerType = TriggerType.Edge,
                TriggerChannel = channels[0],
                CaptureChannels = channels.Select(c => new AnalyzerChannel { ChannelNumber = c }).ToArray()
            };

            var done = new TaskCompletionSource<bool>();
            error = drv.StartCapture(session, e => done.TrySetResult(e.Success));
            return error == CaptureError.None && done.Task.Wait(10000) && done.Task.Result;
        }

        public static int Run(string? examplesDir)
        {
            using (var drv = Connect(true))
            {
                Check("TC-01", "ID handshake and version", drv.DeviceVersion == SimulatedDevice.Version && drv.ChannelCount == 24);
                Check("TC-02", "Bank commands available on V6_1", drv.SupportsBankControl);

                var st = drv.GetBankStatus();
                Check("TC-03", "Safe power-up state (all banks capture, 3300 mV)", st != null && st.OutputMask == 0 && st.Millivolts.All(v => v == 3300) && st.ExpanderPresent && st.DacPresent && !st.SignalRunning);

                Check("TC-04", "Set bank voltages", drv.SetBankVoltages(new ushort[] { 1800, 2500, 0 }) == DeviceCommandResult.Ok);
                st = drv.GetBankStatus();
                Check("TC-05", "Voltage 0 keeps the current value", st != null && st.Millivolts.SequenceEqual(new ushort[] { 1800, 2500, 3300 }));
                Check("TC-06", "Voltage below range rejected", drv.SetBankVoltages(new ushort[] { 1000, 0, 0 }) == DeviceCommandResult.BadParams);
                Check("TC-07", "Voltage above range rejected", drv.SetBankVoltages(new ushort[] { 0, 0, 5000 }) == DeviceCommandResult.BadParams);

                var pattern = Enumerable.Range(0, 100).Select(i => (i & 1) == 0 ? 0x00FFu : 0xFF00u).ToArray();
                Check("TC-08", "Upload alternating pattern (several chunks)", drv.UploadSignal(pattern) == DeviceCommandResult.Ok);
                Check("TC-09", "Start without output bank rejected", drv.StartSignal(1000000, pattern.Length, 1, out _) == DeviceCommandResult.NoOutputBank);

                Check("TC-10", "Set bank 1 to output", drv.SetBankDirections(0b001) == DeviceCommandResult.Ok);
                var res = drv.StartSignal(1000000, pattern.Length, 0, out uint actual);
                Check("TC-11", "Start endless signal output at 1 MHz", res == DeviceCommandResult.Ok && actual == 1000000, $"{res}, {actual} Hz");
                Check("TC-12", "Status reports running output", drv.GetBankStatus()?.SignalRunning == true);

                Check("TC-13", "Capture on an output channel is refused", !Capture(drv, new[] { 0, 1 }, out _, out var err) && err == CaptureError.HardwareError, err.ToString());

                bool ok = Capture(drv, new[] { 8, 9, 16 }, out var session, out err);
                //Simulator data: channel N toggles every 2^(N%16) samples
                bool dataOk = ok && session.CaptureChannels.All(c => c.Samples != null && c.Samples.Length == session.TotalSamples &&
                    Enumerable.Range(0, c.Samples.Length).All(s => c.Samples[s] == ((s >> (c.ChannelNumber % 16)) & 1)));
                Check("TC-14", "Capture on input banks while generating", dataOk, err.ToString());

                Check("TC-15", "Stop signal output", drv.StopSignal() == DeviceCommandResult.Ok && drv.GetBankStatus()?.SignalRunning == false);
                Check("TC-16", "Finite loops end by themselves", drv.StartSignal(1000000, 100, 2, out _) == DeviceCommandResult.Ok && WaitStopped(drv));
                Check("TC-17", "Sample rate above sysclk / 3 rejected", drv.StartSignal(200000000, 100, 1, out _) == DeviceCommandResult.BadParams);
                Check("TC-18", "Pattern longer than buffer rejected", drv.UploadSignal(new uint[BankStatus.MaxSignalSamples + 1]) == DeviceCommandResult.BadParams);
                Check("TC-19", "All-zero / all-one patterns upload", drv.UploadSignal(new uint[64]) == DeviceCommandResult.Ok && drv.UploadSignal(Enumerable.Repeat(0xFFFFFFu, 64).ToArray()) == DeviceCommandResult.Ok);
                Check("TC-20", "Back to capture direction", drv.SetBankDirections(0) == DeviceCommandResult.Ok && drv.GetBankStatus()?.OutputMask == 0);
                Check("TC-21", "Capture all 24 channels after output", Capture(drv, Enumerable.Range(0, 24).ToArray(), out _, out err), err.ToString());
            }

            using (var drv = Connect(false))
            {
                Check("TC-22", "Missing I2C: voltage reports no device", drv.SetBankVoltages(new ushort[] { 1800, 0, 0 }) == DeviceCommandResult.NoDevice);
                Check("TC-23", "Missing I2C: output direction refused", drv.SetBankDirections(1) == DeviceCommandResult.NoDevice);
                var st = drv.GetBankStatus();
                Check("TC-24", "Missing I2C: status shows absent devices", st != null && !st.ExpanderPresent && !st.DacPresent && st.OutputMask == 0);
                Check("TC-25", "Missing I2C: capture still works", Capture(drv, new[] { 0, 1, 2 }, out _, out var err), err.ToString());
            }

            if (examplesDir != null)
                TestVcd(examplesDir);

            Console.WriteLine($"{passed} passed, {failed} failed");
            return failed == 0 ? 0 : 1;
        }

        static bool WaitStopped(LogicAnalyzerDriver drv)
        {
            for (int buc = 0; buc < 50; buc++)
            {
                if (drv.GetBankStatus()?.SignalRunning == false)
                    return true;
                Thread.Sleep(20);
            }
            return false;
        }

        static void TestVcd(string dir)
        {
            var alt = VcdFile.Load(Path.Combine(dir, "alternating.vcd"));
            var samples = alt.ToSamples(Enumerable.Range(0, 8).ToArray(), alt.GetNaturalFrequency(), BankStatus.MaxSignalSamples);
            Check("TC-30", "VCD alternating: 8 signals, 1 MHz, 0x55/0xAA samples", alt.Signals.Count == 8 && Math.Abs(alt.GetNaturalFrequency() - 1e6) < 1 &&
                samples.Length == 64 && samples.Select((v, i) => v == (i % 2 == 0 ? 0xAAu : 0x55u)).All(b => b));

            var zero = VcdFile.Load(Path.Combine(dir, "all_zero.vcd"));
            var one = VcdFile.Load(Path.Combine(dir, "all_one.vcd"));
            Check("TC-31", "VCD all-zero / all-one", zero.ToSamples(Enumerable.Range(0, 8).ToArray(), 1e6, 4096).All(v => v == 0) &&
                one.ToSamples(Enumerable.Range(0, 8).ToArray(), 1e6, 4096).All(v => v == 0xFF));

            var i2c = VcdFile.Load(Path.Combine(dir, "i2c_address_0x43.vcd"));
            var map = new[] { 16, -1 }; //only SCL, on channel 17
            var i2cSamples = i2c.ToSamples(map, i2c.GetNaturalFrequency(), 4096);
            Check("TC-32", "VCD channel mapping and unused signals", i2cSamples.All(v => (v & ~(1u << 16)) == 0) && i2cSamples.Any(v => v != 0));

            Check("TC-33", "VCD too long for the buffer rejected", Throws(() => i2c.ToSamples(new[] { 0, 1 }, 1e9, 4096)));

            //clk toggles every 1 us, the 4 bit counter increments on each rising edge
            var bus = VcdFile.Load(Path.Combine(dir, "vector_bus.vcd"));
            var busSamples = bus.ToSamples(new[] { 0, 1, 2, 3, 4 }, bus.GetNaturalFrequency(), 4096);
            Check("TC-35", "VCD vector bus split into bits (clk + count[0..3])",
                bus.Signals.Select(s => s.Name).SequenceEqual(new[] { "clk", "count[0]", "count[1]", "count[2]", "count[3]" }) &&
                busSamples.Length == 34 && Enumerable.Range(0, 33).All(s => busSamples[s] == (uint)((s % 2) | ((((s + 1) / 2) % 16) << 1))));

            foreach (var file in Directory.GetFiles(Path.Combine(dir, "invalid"), "*.vcd").OrderBy(f => f))
                Check("TC-34", $"VCD invalid file rejected: {Path.GetFileName(file)}", Throws(() => VcdFile.Load(file)));
        }

        static bool Throws(Action a)
        {
            try { a(); return false; }
            catch (VcdException) { return true; }
        }
    }
}
