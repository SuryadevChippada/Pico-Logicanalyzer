using System.Text;

namespace DeviceSimulator
{
    /// <summary>
    /// Software model of the RP2350 firmware (protocol V6_1). Mirrors LogicAnalyzer.c, LogicAnalyzer_Banks.c
    /// and LogicAnalyzer_SignalGen.c: same framing, replies, limits and safety checks. Keep it in sync with
    /// Firmware/PROTOCOL.md when the firmware changes.
    /// </summary>
    public class SimulatedDevice
    {
        public const string Version = "LOGIC_ANALYZER_SIMULATOR_V6_1";
        public const int MaxFrequency = 100000000;
        public const int BlastFrequency = 200000000;
        public const int BufferSize = 128 * 3 * 1024;
        public const int Channels = 24;
        public const int SysClock = 400000000;
        public const int SignalSamples = 4096;
        public const int ChunkSamples = 32;
        public const int MinMv = 1200, MaxMv = 3300, DefaultMv = 3300;

        //Simulated I2C breakout presence (false = board without / broken FXL6408 + DAC43204)
        public bool I2cPresent { get; }

        public byte OutputMask { get; private set; }
        public ushort[] Millivolts { get; } = new ushort[3];
        public uint[] SignalBuffer { get; } = new uint[SignalSamples];
        public bool SignalRunning => signalEnd.HasValue && DateTime.UtcNow < signalEnd.Value;

        DateTime? signalEnd;
        readonly List<byte> frame = new List<byte>();
        Stream stream = Stream.Null;

        public SimulatedDevice(bool I2cPresent = true)
        {
            this.I2cPresent = I2cPresent;
            for (int buc = 0; buc < 3; buc++)
                Millivolts[buc] = (ushort)(I2cPresent ? DefaultMv : 0);
        }

        /// <summary>Processes bytes of one host connection until it closes, state is kept between connections</summary>
        public void Run(Stream Stream)
        {
            stream = Stream;
            frame.Clear();
            var buf = new byte[1024];
            int read;
            while ((read = stream.Read(buf, 0, buf.Length)) > 0)
                for (int buc = 0; buc < read; buc++)
                    Feed(buf[buc]);
        }

        void Feed(byte b)
        {
            frame.Add(b);

            if (frame.Count == 1 && frame[0] != 0x55) { frame.Clear(); return; }
            if (frame.Count == 2 && frame[1] != 0xAA) { frame.Clear(); return; }
            if (frame.Count >= 512) { Reply("ERR_MSG_OVERFLOW"); frame.Clear(); return; }
            if (frame.Count < 5 || frame[^2] != 0xAA || frame[^1] != 0x55)
                return;

            //Unescape everything between start and stop condition
            var data = new List<byte>();
            for (int buc = 2; buc < frame.Count - 2; buc++)
            {
                if (frame[buc] == 0xF0 && buc + 1 < frame.Count - 2)
                    data.Add((byte)(frame[++buc] ^ 0xF0));
                else
                    data.Add(frame[buc]);
            }
            frame.Clear();

            if (data.Count == 0)
                return;

            Process(data[0], data.Skip(1).ToArray());
        }

        void Reply(string line)
        {
            var bytes = Encoding.ASCII.GetBytes(line + "\n");
            stream.Write(bytes);
            stream.Flush();
        }

        static ushort R16(byte[] p, int o) => (ushort)(p[o] | (p[o + 1] << 8));
        static uint R32(byte[] p, int o) => (uint)(p[o] | (p[o + 1] << 8) | (p[o + 2] << 16) | (p[o + 3] << 24));

        bool ChannelIsOutput(int ch) => ch < 24 && (OutputMask & (1 << (ch / 8))) != 0;

        void Process(byte cmd, byte[] p)
        {
            switch (cmd)
            {
                case 0:
                    if (p.Length != 0) { Reply("ERR_UNKNOWN_MSG"); break; }
                    Reply(Version);
                    Reply($"FREQ:{MaxFrequency}");
                    Reply($"BLASTFREQ:{BlastFrequency}");
                    Reply($"BUFFER:{BufferSize}");
                    Reply($"CHANNELS:{Channels}");
                    break;

                case 1:
                    Capture(p);
                    break;

                case 2:
                case 3:
                    Reply("ERR_UNSUPPORTED");
                    break;

                case 4:
                    Reply("RESTARTING_BOOTLOADER");
                    break;

                case 5: Reply("BLINKON"); break;
                case 6: Reply("BLINKOFF"); break;

                case 7:
                    {
                        if (p.Length != 6) { Reply("ERR_PARAM"); break; }
                        string result = "VOLTAGE_SET";
                        for (int bank = 0; bank < 3; bank++)
                        {
                            ushort mv = R16(p, bank * 2);
                            if (mv == 0) continue;
                            if (mv < MinMv || mv > MaxMv) { result = "ERR_PARAM"; break; }
                            if (!I2cPresent) { result = "ERR_NO_DEVICE"; break; }
                            Millivolts[bank] = mv;
                        }
                        Reply(result);
                    }
                    break;

                case 8:
                    if (p.Length != 1) { Reply("ERR_PARAM"); break; }
                    {
                        byte mask = (byte)(p[0] & 7);
                        if (mask != 0 && !I2cPresent) { Reply("ERR_NO_DEVICE"); break; }
                        if (mask != OutputMask)
                            signalEnd = null;
                        OutputMask = mask;
                        Reply("DIRECTION_SET");
                    }
                    break;

                case 9:
                    Reply($"BANKS:{OutputMask}:{Millivolts[0]}:{Millivolts[1]}:{Millivolts[2]}:{(I2cPresent ? 1 : 0)}:{(I2cPresent ? 1 : 0)}:{(SignalRunning ? 1 : 0)}");
                    break;

                case 10:
                    {
                        if (p.Length < 3 || p[2] == 0 || p[2] > ChunkSamples || p.Length != 3 + p[2] * 4) { Reply("ERR_PARAM"); break; }
                        int offset = R16(p, 0);
                        if (offset + p[2] > SignalSamples) { Reply("ERR_PARAM"); break; }
                        for (int buc = 0; buc < p[2]; buc++)
                            SignalBuffer[offset + buc] = R32(p, 3 + buc * 4);
                        Reply("SIGNAL_DATA_OK");
                    }
                    break;

                case 11:
                    {
                        signalEnd = null;
                        if (p.Length != 8) { Reply("ERR_PARAM"); break; }
                        uint freq = R32(p, 0);
                        int samples = R16(p, 4);
                        int loops = R16(p, 6);
                        if (samples == 0 || samples > SignalSamples || freq == 0) { Reply("ERR_PARAM"); break; }
                        uint cycles = (uint)((SysClock + freq / 2) / freq);
                        if (cycles < 3) { Reply("ERR_PARAM"); break; }
                        if (OutputMask == 0) { Reply("ERR_NO_OUTPUT"); break; }

                        uint actual = SysClock / cycles;
                        signalEnd = loops == 0 ? DateTime.MaxValue : DateTime.UtcNow.AddSeconds((double)samples * loops / actual);
                        Reply($"SIGNAL_STARTED:{actual}");
                    }
                    break;

                case 12:
                    signalEnd = null;
                    Reply("SIGNAL_STOPPED");
                    break;

                default:
                    Reply("ERR_UNKNOWN_MSG");
                    break;
            }
        }

        void Capture(byte[] p)
        {
            //CAPTURE_REQUEST layout (natural alignment, see LogicAnalyzer_Structs.h)
            if (p.Length < 47) { Reply("CAPTURE_ERROR"); return; }

            int channelCount = p[30];
            var channels = p.Skip(6).Take(Math.Min(channelCount, 24)).ToArray();
            uint pre = R32(p, 36), post = R32(p, 40);
            int loops = p[44];
            int mode = p[46];
            long total = pre + (long)post * (loops + 1);
            int width = mode == 0 ? 1 : mode == 1 ? 2 : 4;

            if (channelCount == 0 || channels.Any(c => ChannelIsOutput(c)) || total * width > BufferSize)
            {
                Reply("CAPTURE_ERROR");
                return;
            }

            Reply("CAPTURE_STARTED");
            //Same pauses as the firmware, the host reads the reply line before the binary data
            Thread.Sleep(100);
            stream.Write(BitConverter.GetBytes((uint)total));
            stream.Flush();
            Thread.Sleep(100);

            //Synthetic data: channel N is a square wave with a period of 2^(N%16 + 1) samples
            var data = new byte[total * width + 1];
            for (long s = 0; s < total; s++)
            {
                uint value = 0;
                for (int buc = 0; buc < channels.Length; buc++)
                    if (((s >> (channels[buc] % 16)) & 1) != 0)
                        value |= 1u << buc;

                for (int b = 0; b < width; b++)
                    data[s * width + b] = (byte)(value >> (8 * b));
            }
            data[^1] = 0; //no burst timestamps
            stream.Write(data);
            stream.Flush();
        }
    }
}
