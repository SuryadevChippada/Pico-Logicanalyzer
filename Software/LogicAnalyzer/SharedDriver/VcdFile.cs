using System.Globalization;

namespace SharedDriver
{
    /// <summary>
    /// Minimal Value Change Dump (IEEE 1364) reader for signal output.
    /// Supports 1 bit variables, x/z values are read as 0. Vectors and real values are rejected.
    /// </summary>
    public class VcdFile
    {
        public double TimescaleSeconds { get; private set; } = 1e-9;
        public List<VcdSignal> Signals { get; } = new List<VcdSignal>();
        public ulong EndTime { get; private set; }

        public static VcdFile Load(string Path)
        {
            using var reader = new StreamReader(Path);
            return Parse(reader);
        }

        public static VcdFile Parse(TextReader Reader)
        {
            var vcd = new VcdFile();
            var byId = new Dictionary<string, VcdSignal>();
            var tokens = Tokenize(Reader).GetEnumerator();
            bool definitions = true;
            bool timeSeen = false;
            ulong time = 0;

            string Next(string context)
            {
                if (!tokens.MoveNext())
                    throw new VcdException($"Unexpected end of file in {context}");
                return tokens.Current;
            }

            List<string> UntilEnd(string context)
            {
                var list = new List<string>();
                string tok;
                while ((tok = Next(context)) != "$end")
                    list.Add(tok);
                return list;
            }

            while (tokens.MoveNext())
            {
                var tok = tokens.Current;

                if (definitions)
                {
                    switch (tok)
                    {
                        case "$timescale":
                            vcd.TimescaleSeconds = ParseTimescale(string.Join("", UntilEnd("$timescale")));
                            break;
                        case "$var":
                            {
                                var parts = UntilEnd("$var");
                                if (parts.Count < 4)
                                    throw new VcdException("Malformed $var declaration");
                                if (parts[1] != "1")
                                    throw new VcdException($"Variable '{parts[3]}' is {parts[1]} bits wide, only 1 bit signals are supported");

                                //The same id can be declared in several scopes, it is one signal
                                if (!byId.ContainsKey(parts[2]))
                                {
                                    var sig = new VcdSignal(parts[3], parts[2]);
                                    byId[parts[2]] = sig;
                                    vcd.Signals.Add(sig);
                                }
                            }
                            break;
                        case "$enddefinitions":
                            UntilEnd("$enddefinitions");
                            definitions = false;
                            break;
                        default:
                            if (tok.StartsWith("$"))
                                UntilEnd(tok); //$date, $version, $comment, $scope, $upscope...
                            else
                                throw new VcdException($"Unexpected '{tok}' in the header");
                            break;
                    }
                    continue;
                }

                if (tok.StartsWith("#"))
                {
                    if (!ulong.TryParse(tok.AsSpan(1), NumberStyles.None, CultureInfo.InvariantCulture, out var t))
                        throw new VcdException($"Invalid time '{tok}'");
                    if (timeSeen && t < time)
                        throw new VcdException($"Time goes backwards at '{tok}'");
                    time = t;
                    timeSeen = true;
                    continue;
                }

                if (tok == "$comment")
                {
                    UntilEnd(tok);
                    continue;
                }

                if (tok.StartsWith("$")) //$dumpvars, $dumpon, $dumpoff, $dumpall and their $end
                    continue;

                char c = char.ToLowerInvariant(tok[0]);
                if (c == 'b' || c == 'r')
                    throw new VcdException("Vector and real values are not supported");

                if ("01xz".IndexOf(c) < 0 || tok.Length < 2)
                    throw new VcdException($"Invalid value change '{tok}'");

                var id = tok.Substring(1);
                if (!byId.TryGetValue(id, out var signal))
                    throw new VcdException($"Value change for undeclared id '{id}'");

                signal.AddChange(time, c == '1');
            }

            if (definitions)
                throw new VcdException("Missing $enddefinitions");
            if (vcd.Signals.Count == 0)
                throw new VcdException("The file has no signals");

            vcd.EndTime = time;
            return vcd;
        }

        static IEnumerable<string> Tokenize(TextReader reader)
        {
            string? line;
            while ((line = reader.ReadLine()) != null)
                foreach (var tok in line.Split((char[]?)null, StringSplitOptions.RemoveEmptyEntries))
                    yield return tok;
        }

        static double ParseTimescale(string text)
        {
            string[] units = { "fs", "ps", "ns", "us", "ms", "s" };
            double[] factors = { 1e-15, 1e-12, 1e-9, 1e-6, 1e-3, 1 };

            for (int buc = 0; buc < units.Length; buc++)
            {
                if (text.EndsWith(units[buc]) && int.TryParse(text.AsSpan(0, text.Length - units[buc].Length), out int mult) && (mult == 1 || mult == 10 || mult == 100))
                    return mult * factors[buc];
            }

            throw new VcdException($"Invalid timescale '{text}'");
        }

        /// <summary>Greatest common divisor of all change times, the natural sample period in timescale units</summary>
        public ulong GetTimeStep()
        {
            ulong gcd = 0;
            foreach (var sig in Signals)
                foreach (var ch in sig.Changes)
                    gcd = Gcd(gcd, ch.Time);
            return gcd == 0 ? 1 : gcd;
        }

        static ulong Gcd(ulong a, ulong b)
        {
            while (b != 0)
                (a, b) = (b, a % b);
            return a;
        }

        /// <summary>Sample rate that reproduces every edge of the file</summary>
        public double GetNaturalFrequency()
        {
            return 1.0 / (GetTimeStep() * TimescaleSeconds);
        }

        /// <summary>
        /// Converts the file into output samples. ChannelMap[i] is the channel (0-23) driven by Signals[i],
        /// -1 leaves the signal unused. The last state is held for one extra sample period.
        /// </summary>
        public uint[] ToSamples(int[] ChannelMap, double Frequency, int MaxSamples)
        {
            if (ChannelMap.Length != Signals.Count)
                throw new ArgumentException("One channel entry per signal is required");
            if (Frequency <= 0)
                throw new ArgumentException("Invalid frequency");

            double unitsPerSample = 1.0 / (Frequency * TimescaleSeconds);
            long count = (long)Math.Floor(EndTime / unitsPerSample) + 1;

            if (count > MaxSamples)
                throw new VcdException($"The file needs {count} samples at {Frequency:0} Hz, the device holds {MaxSamples}");

            var samples = new uint[count];

            for (int s = 0; s < Signals.Count; s++)
            {
                if (ChannelMap[s] < 0)
                    continue;

                uint mask = 1u << ChannelMap[s];
                var changes = Signals[s].Changes;
                int idx = -1;

                for (long buc = 0; buc < count; buc++)
                {
                    double t = buc * unitsPerSample;
                    while (idx + 1 < changes.Count && changes[idx + 1].Time <= t + 1e-9)
                        idx++;

                    if (idx >= 0 && changes[idx].Value)
                        samples[buc] |= mask;
                }
            }

            return samples;
        }
    }

    public class VcdSignal
    {
        public string Name { get; }
        public string Id { get; }
        public List<(ulong Time, bool Value)> Changes { get; } = new List<(ulong, bool)>();

        public VcdSignal(string Name, string Id)
        {
            this.Name = Name;
            this.Id = Id;
        }

        internal void AddChange(ulong time, bool value)
        {
            //Several changes at the same time: the last one wins
            if (Changes.Count > 0 && Changes[^1].Time == time)
                Changes[^1] = (time, value);
            else
                Changes.Add((time, value));
        }
    }

    public class VcdException : Exception
    {
        public VcdException(string Message) : base(Message) { }
    }
}
