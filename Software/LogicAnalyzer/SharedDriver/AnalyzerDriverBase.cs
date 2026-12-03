using System;
using System.Collections.Generic;
using System.Linq;
using System.Runtime.InteropServices;
using System.Text;
using System.Threading.Tasks;

namespace SharedDriver
{
    public abstract class AnalyzerDriverBase : IDisposable
    {
        #region Public Properties
        public abstract string? DeviceVersion { get; }
        public abstract int BlastFrequency { get; }
        public abstract int MaxFrequency { get; }
        public virtual int MinFrequency { get { return (MaxFrequency * 2) / 65535; } }
        public abstract int ChannelCount { get; }
        public abstract int BufferSize { get; }
        public abstract AnalyzerDriverType DriverType { get; }
        public abstract bool IsNetwork { get; }
        public abstract bool IsCapturing { get; }
        public object? Tag { get; set; }
        #endregion

        #region Events
        public abstract event EventHandler<CaptureEventArgs>? CaptureCompleted;
        #endregion

        #region Capture Methods
        public abstract CaptureError StartCapture(CaptureSession Session, Action<CaptureEventArgs>? CaptureCompletedHandler = null);
        public abstract bool StopCapture();
        public abstract bool EnterBootloader();
        #endregion

        #region Device info
        public virtual CaptureMode GetCaptureMode(int[] Channels)
        {
            var maxChannel = Channels.DefaultIfEmpty(0).Max();
            return maxChannel < 8 ? CaptureMode.Channels_8 : (maxChannel < 16 ? CaptureMode.Channels_16 : CaptureMode.Channels_24);
        }
        public virtual CaptureLimits GetLimits(int[] Channels)
        {
            var mode = GetCaptureMode(Channels);

            int totalSamples = BufferSize / (mode == CaptureMode.Channels_8 ? 1 : (mode == CaptureMode.Channels_16 ? 2 : 4));

            var limits = new CaptureLimits
            {
                MinPreSamples = 2,
                MaxPreSamples = totalSamples / 10,
                MinPostSamples = 2,
                MaxPostSamples = totalSamples - 2,
            };

            return limits;
        }

        public virtual AnalyzerDeviceInfo GetDeviceInfo()
        {
            List<CaptureLimits> limits = new List<CaptureLimits>();

            limits.Add(GetLimits(Enumerable.Range(0,7).ToArray()));
            limits.Add(GetLimits(Enumerable.Range(0, 15).ToArray()));
            limits.Add(GetLimits(Enumerable.Range(0, 23).ToArray()));

            return new AnalyzerDeviceInfo
            {
                Name = DeviceVersion ?? "Unknown",
                MaxFrequency = MaxFrequency,
                BlastFrequency = BlastFrequency,
                Channels = ChannelCount,
                BufferSize = BufferSize,
                ModeLimits = limits.ToArray()
            };
        }

        #endregion

        #region Network Methods
        public virtual string? GetVoltageStatus()
        {
            return "UNSUPPORTED";
        }
        public virtual bool SendNetworkConfig(string AccesPointName, string Password, string IPAddress, ushort Port)
        {
            return false;
        }
        #endregion

        #region Bank configuration and signal output (protocol V6_1)
        /// <summary>True if the device understands the bank and signal output commands</summary>
        public virtual bool SupportsBankControl { get { return false; } }
        /// <summary>Sets the logic voltage of the 3 banks in millivolts, 0 keeps the current value</summary>
        public virtual DeviceCommandResult SetBankVoltages(ushort[] Millivolts) { return DeviceCommandResult.Unsupported; }
        /// <summary>Sets which banks drive their channels (bit N = bank N outputs)</summary>
        public virtual DeviceCommandResult SetBankDirections(byte OutputMask) { return DeviceCommandResult.Unsupported; }
        public virtual BankStatus? GetBankStatus() { return null; }
        /// <summary>Uploads a pattern, sample bit N drives channel N + 1</summary>
        public virtual DeviceCommandResult UploadSignal(uint[] Samples) { return DeviceCommandResult.Unsupported; }
        public virtual DeviceCommandResult StartSignal(uint Frequency, int SampleCount, ushort Loops, out uint ActualFrequency) { ActualFrequency = 0; return DeviceCommandResult.Unsupported; }
        public virtual DeviceCommandResult StopSignal() { return DeviceCommandResult.Unsupported; }
        #endregion

        #region IDisposable Implementation
        public virtual void Dispose()
        {
        }
        #endregion

        #region Protected types
        protected class OutputPacket
        {
            List<byte> dataBuffer = new List<byte>();

            public void AddByte(byte newByte)
            {
                dataBuffer.Add(newByte);
            }

            public void AddBytes(IEnumerable<byte> newBytes)
            {
                dataBuffer.AddRange(newBytes);
            }

            public void AddString(string newString)
            {
                dataBuffer.AddRange(Encoding.ASCII.GetBytes(newString));
            }

            public void AddStruct(object newStruct)
            {
                int rawSize = Marshal.SizeOf(newStruct);
                IntPtr buffer = Marshal.AllocHGlobal(rawSize);
                Marshal.StructureToPtr(newStruct, buffer, false);
                byte[] rawDatas = new byte[rawSize];
                Marshal.Copy(buffer, rawDatas, 0, rawSize);
                Marshal.FreeHGlobal(buffer);
                dataBuffer.AddRange(rawDatas);
            }

            public void Clear()
            {
                dataBuffer.Clear();
            }

            public byte[] Serialize()
            {
                List<byte> finalData = new List<byte>();
                finalData.Add(0x55);
                finalData.Add(0xAA);

                for (int buc = 0; buc < dataBuffer.Count; buc++)
                {
                    if (dataBuffer[buc] == 0xAA || dataBuffer[buc] == 0x55 || dataBuffer[buc] == 0xF0)
                    {
                        finalData.Add(0xF0);
                        finalData.Add((byte)(dataBuffer[buc] ^ 0xF0));
                    }
                    else
                        finalData.Add(dataBuffer[buc]);
                }


                finalData.Add(0xAA);
                finalData.Add(0x55);

                return finalData.ToArray();

            }
        }

        [StructLayout(LayoutKind.Sequential)]
        protected struct CaptureRequest
        {
            public byte triggerType;
            public byte trigger;
            public byte invertedOrCount;
            public UInt16 triggerValue;
            [MarshalAs(UnmanagedType.ByValArray, SizeConst = 24)]
            public byte[] channels;
            public byte channelCount;
            public UInt32 frequency;
            public UInt32 preSamples;
            public UInt32 postSamples;
            public byte loopCount;
            public byte measure;
            public byte captureMode;
            //Must match CAPTURE_REQUEST in the firmware byte by byte, bank voltages are sent with
            //their own command (see SetBankVoltages) before the capture starts.
        }

        [StructLayout(LayoutKind.Sequential)]
        protected unsafe struct NetConfig
        {
            public fixed byte AccessPointName[33];
            public fixed byte Password[64];
            public fixed byte IPAddress[16];
            public UInt16 Port;
        }
        #endregion
    }

    public class AnalyzerDeviceInfo
    {
        public required string Name { get; set; }
        public int MaxFrequency { get; set; }
        public int BlastFrequency { get; set; }
        public int Channels { get; set; }
        public int BufferSize { get; set; }
        public required CaptureLimits[] ModeLimits { get; set; }
    }
    public enum CaptureMode
    {
        Channels_8 = 0,
        Channels_16 = 1,
        Channels_24 = 2
    }
    public class CaptureEventArgs : EventArgs
    {
        public bool Success { get; set; }
        public required CaptureSession Session { get; set; }
    }
    public enum AnalyzerDriverType
    {
        Serial,
        Network,
        Multi,
        Emulated
    }
    public enum DeviceCommandResult
    {
        Ok,
        BadParams,
        NoDevice,
        Unsupported,
        Busy,
        NoOutputBank,
        CommunicationError
    }
    public class BankStatus
    {
        public const int BankCount = 3;
        public const int ChannelsPerBank = 8;
        public const int MaxSignalSamples = 4096;
        public const int MinMillivolts = 1200;
        public const int MaxMillivolts = 3300;

        public byte OutputMask { get; set; }
        public ushort[] Millivolts { get; set; } = new ushort[BankCount];
        public bool ExpanderPresent { get; set; }
        public bool DacPresent { get; set; }
        public bool SignalRunning { get; set; }

        /// <summary>Parses the firmware reply "BANKS:dir:mv1:mv2:mv3:expander:dac:signal"</summary>
        public static BankStatus? Parse(string? Line)
        {
            if (Line == null || !Line.StartsWith("BANKS:"))
                return null;

            var parts = Line.Substring(6).Split(':');
            if (parts.Length != 7 || parts.Any(p => !int.TryParse(p, out _)))
                return null;

            var v = parts.Select(int.Parse).ToArray();
            return new BankStatus
            {
                OutputMask = (byte)v[0],
                Millivolts = new ushort[] { (ushort)v[1], (ushort)v[2], (ushort)v[3] },
                ExpanderPresent = v[4] != 0,
                DacPresent = v[5] != 0,
                SignalRunning = v[6] != 0
            };
        }
    }
    public enum CaptureError
    {
        None,
        Busy,
        BadParams,
        HardwareError,
        UnexpectedError
    }
}
