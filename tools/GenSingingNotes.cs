using System;
using System.IO;

class GenSingingNotes {
    const int Rate = 48000;
    const int NoteSamples = Rate / 2; // 0.5s
    const int Notes = 12;

    static double MidiFreq(int midi) {
        return 440.0 * Math.Pow(2.0, (midi - 69) / 12.0);
    }

    static void Main() {
        int total = NoteSamples * Notes;
        float[] samples = new float[total];
        double[] cents = { -16, -8, -3, 4, 9, 17 };
        double[] harm = { 1.0, 0.72, 0.48, 0.32, 0.2, 0.12, 0.07, 0.04 };

        for (int n = 0; n < Notes; n++) {
            double f0 = MidiFreq(60 + n); // C4 .. B4
            int baseIx = n * NoteSamples;
            for (int i = 0; i < NoteSamples; i++) {
                double t = i / (double)Rate;
                double env;
                if (t < 0.035) env = t / 0.035;
                else if (t > 0.40) env = Math.Max(0.0, (0.47 - t) / 0.07);
                else env = 1.0;
                double vib = 1.0 + 0.007 * Math.Sin(2 * Math.PI * 5.1 * t);
                double s = 0;
                for (int v = 0; v < cents.Length; v++) {
                    double f = f0 * Math.Pow(2.0, cents[v] / 1200.0) * vib;
                    // Soft octave under the choir for body.
                    s += 0.22 * Math.Sin(2 * Math.PI * (f * 0.5) * t);
                    for (int h = 1; h <= harm.Length; h++) {
                        double hf = f * h;
                        if (hf >= Rate * 0.45) break;
                        double form = 0.28
                            + 1.00 * Math.Exp(-Math.Pow((hf - 780) / 260.0, 2))
                            + 0.75 * Math.Exp(-Math.Pow((hf - 1180) / 300.0, 2))
                            + 0.40 * Math.Exp(-Math.Pow((hf - 2500) / 480.0, 2));
                        s += harm[h - 1] * form * Math.Sin(2 * Math.PI * hf * t + h * 0.4 + v);
                    }
                }
                samples[baseIx + i] = (float)(s * env);
            }
            float peak = 0.0001f;
            for (int i = 0; i < NoteSamples; i++)
                peak = Math.Max(peak, Math.Abs(samples[baseIx + i]));
            float gain = 0.78f / peak;
            for (int i = 0; i < NoteSamples; i++)
                samples[baseIx + i] *= gain;
        }

        string path = Path.Combine("assets", "sounds", "Effect", "singing_notes.wav");
        Directory.CreateDirectory(Path.GetDirectoryName(path));
        using (var fs = new FileStream(path, FileMode.Create, FileAccess.Write))
        using (var w = new BinaryWriter(fs)) {
            int dataBytes = total * 2;
            w.Write(System.Text.Encoding.ASCII.GetBytes("RIFF"));
            w.Write(36 + dataBytes);
            w.Write(System.Text.Encoding.ASCII.GetBytes("WAVE"));
            w.Write(System.Text.Encoding.ASCII.GetBytes("fmt "));
            w.Write(16);
            w.Write((short)1);
            w.Write((short)1);
            w.Write(Rate);
            w.Write(Rate * 2);
            w.Write((short)2);
            w.Write((short)16);
            w.Write(System.Text.Encoding.ASCII.GetBytes("data"));
            w.Write(dataBytes);
            for (int i = 0; i < total; i++) {
                float x = Math.Max(-1f, Math.Min(1f, samples[i]));
                w.Write((short)Math.Round(x * 32767.0));
            }
        }
        Console.WriteLine("Wrote " + Path.GetFullPath(path) + " bytes=" + (44 + total * 2) + " seconds=" + (total / (double)Rate).ToString("0.000"));
    }
}
