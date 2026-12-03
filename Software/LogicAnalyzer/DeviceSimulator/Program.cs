using System.Net;
using System.Net.Sockets;
using SharedDriver;

namespace DeviceSimulator
{
    /// <summary>
    /// Usage:
    ///   DeviceSimulator [--port 4045] [--no-i2c]     serve the protocol over TCP, connect the GUI to 127.0.0.1:4045
    ///   DeviceSimulator --selftest [examplesDir]      run the protocol test cases, exit code 0 = all passed
    /// </summary>
    public static class Program
    {
        public static int Main(string[] args)
        {
            if (args.Contains("--selftest"))
            {
                int idx = Array.IndexOf(args, "--selftest");
                string? examples = idx + 1 < args.Length ? args[idx + 1] : null;
                return SelfTest.Run(examples);
            }

            int port = 4045;
            int portIdx = Array.IndexOf(args, "--port");
            if (portIdx >= 0 && (portIdx + 1 >= args.Length || !int.TryParse(args[portIdx + 1], out port)))
            {
                Console.Error.WriteLine("Invalid --port value");
                return 1;
            }

            bool i2c = !args.Contains("--no-i2c");
            var listener = Start(port, i2c);
            Console.WriteLine($"Simulator listening on 127.0.0.1:{((IPEndPoint)listener.LocalEndpoint).Port} (I2C devices {(i2c ? "present" : "missing")}), Ctrl+C to exit");
            Thread.Sleep(Timeout.Infinite);
            return 0;
        }

        /// <summary>Starts a listener serving one client at a time, port 0 picks a free port</summary>
        public static TcpListener Start(int Port, bool I2cPresent)
        {
            var listener = new TcpListener(IPAddress.Loopback, Port);
            listener.Start();

            new Thread(() =>
            {
                //Device state survives reconnections, like the real board (StopCapture reconnects)
                var device = new SimulatedDevice(I2cPresent);
                while (true)
                {
                    TcpClient client;
                    try { client = listener.AcceptTcpClient(); }
                    catch { return; }

                    using (client)
                    {
                        try
                        {
                            device.Run(client.GetStream());
                        }
                        catch (IOException) { }
                    }
                }
            }) { IsBackground = true }.Start();

            return listener;
        }
    }
}
