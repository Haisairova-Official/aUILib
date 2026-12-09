using System;

namespace AuiLib {
    public sealed class Canvas {
        public readonly uint[] Pixels;
        public readonly int Width, Height;

        public Canvas(int width, int height, uint background = 0xff000000) {
            if (width < 1 || height < 1 || width > 16384 || height > 16384)
                throw new ArgumentOutOfRangeException();
            Width = width; Height = height;
            Pixels = new uint[width * height];
            for (int i = 0; i < Pixels.Length; i++) Pixels[i] = background;
        }

        public unsafe void Round(AuiRect r, int radius, uint color) {
            if (r.x < -16384 || r.x > 16384 || r.y < -16384 || r.y > 16384 ||
                r.w < 0 || r.w > 16384 || r.h < 0 || r.h > 16384 || radius < 0 || radius > 16384)
                throw new ArgumentOutOfRangeException();
            fixed (uint* pixels = Pixels) {
                AuiSurface s = new AuiSurface { pixels = pixels, width = Width, height = Height, stride = Width };
                Native.aui_round(&s, &r, radius, color);
            }
        }
    }
}
