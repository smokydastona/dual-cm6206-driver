// Minimal C# IOCTL wrapper example for CMVADR.
// Matches the function numbers and structs in cmvadr/driver/ioctls.h.
//
// Usage sketch:
//   using var game = new CmvadrDevice("CMVADR_Game");
//   var fmt = game.GetFormat();
//   game.OpenStream();
//   var (frames, pcm) = game.Read(framesRequested: 480);
//
// NOTE: For IOCTL_CMVADR_READ (METHOD_OUT_DIRECT), we still use DeviceIoControl
// with a managed byte[] output buffer; Windows will pin/copy as needed.
// For high performance, consider using an unmanaged buffer.

using System;
using System.ComponentModel;
using System.Runtime.InteropServices;
using Microsoft.Win32.SafeHandles;

internal sealed class CmvadrDevice : IDisposable
{
    private readonly SafeFileHandle _handle;

    public CmvadrDevice(string dosNameWithoutPrefix)
    {
        var path = "\\\\.\\" + dosNameWithoutPrefix;
        _handle = CreateFile(
            path,
            GENERIC_READ,
            FILE_SHARE_READ | FILE_SHARE_WRITE,
            IntPtr.Zero,
            OPEN_EXISTING,
            FILE_ATTRIBUTE_NORMAL,
            IntPtr.Zero);

        if (_handle.IsInvalid)
            throw new Win32Exception(Marshal.GetLastWin32Error(), $"CreateFile failed: {path}");
    }

    public void OpenStream()
    {
        DeviceIoControlOrThrow(IOCTL_CMVADR_OPEN_STREAM, null, 0, null, 0, out _);
    }

    public CmvadrAudioFormat GetFormat()
    {
        var outBuf = new byte[Marshal.SizeOf<CmvadrAudioFormat>()];
        DeviceIoControlOrThrow(IOCTL_CMVADR_GET_FORMAT, null, 0, outBuf, outBuf.Length, out var bytesReturned);
        if (bytesReturned < outBuf.Length)
            throw new InvalidOperationException("GET_FORMAT returned too few bytes");

        return MemoryMarshalRead<CmvadrAudioFormat>(outBuf);
    }

    public (uint FramesReturned, byte[] PcmPayload) Read(uint framesRequested)
    {
        var req = new CmvadrReadRequest { RequestedFrames = framesRequested };
        var inBuf = StructToBytes(req);

        // Output layout: uint FramesReturned + PCM payload
        // Size this to your preferred max read. Example: up to 4096 frames of 8ch float @ 48k.
        // You can also compute this from GetFormat().
        var outBuf = new byte[4 + 4096 * 8 * 4];

        DeviceIoControlOrThrow(IOCTL_CMVADR_READ, inBuf, inBuf.Length, outBuf, outBuf.Length, out var bytesReturned);
        if (bytesReturned < 4)
            return (0, Array.Empty<byte>());

        var framesReturned = BitConverter.ToUInt32(outBuf, 0);
        var payloadLen = (int)bytesReturned - 4;
        var payload = new byte[payloadLen];
        Buffer.BlockCopy(outBuf, 4, payload, 0, payloadLen);
        return (framesReturned, payload);
    }

    public void Dispose()
    {
        _handle?.Dispose();
    }

    // --- Interop + helpers ---

    private const uint FILE_DEVICE_UNKNOWN = 0x00000022;
    private const uint METHOD_BUFFERED = 0;
    private const uint METHOD_OUT_DIRECT = 2;
    private const uint FILE_READ_DATA = 0x0001;

    // CTL_CODE(FILE_DEVICE_UNKNOWN, 0x801, METHOD_BUFFERED,  FILE_READ_DATA)
    private const uint IOCTL_CMVADR_OPEN_STREAM = (FILE_DEVICE_UNKNOWN << 16) | (FILE_READ_DATA << 14) | (0x801u << 2) | METHOD_BUFFERED;
    // CTL_CODE(FILE_DEVICE_UNKNOWN, 0x802, METHOD_OUT_DIRECT, FILE_READ_DATA)
    private const uint IOCTL_CMVADR_READ        = (FILE_DEVICE_UNKNOWN << 16) | (FILE_READ_DATA << 14) | (0x802u << 2) | METHOD_OUT_DIRECT;
    // CTL_CODE(FILE_DEVICE_UNKNOWN, 0x803, METHOD_BUFFERED,  FILE_READ_DATA)
    private const uint IOCTL_CMVADR_GET_FORMAT  = (FILE_DEVICE_UNKNOWN << 16) | (FILE_READ_DATA << 14) | (0x803u << 2) | METHOD_BUFFERED;

    [StructLayout(LayoutKind.Sequential, Pack = 1)]
    public struct CmvadrAudioFormat
    {
        public uint SampleRate;
        public uint BitsPerSample;
        public uint Channels;

        public override string ToString() => $"{SampleRate} Hz, {BitsPerSample} bps, {Channels} ch";
    }

    [StructLayout(LayoutKind.Sequential, Pack = 1)]
    public struct CmvadrReadRequest
    {
        public uint RequestedFrames;
    }

    private static T MemoryMarshalRead<T>(byte[] bytes) where T : unmanaged
    {
        if (bytes.Length < Marshal.SizeOf<T>())
            throw new ArgumentException("Buffer too small", nameof(bytes));
        return MemoryMarshal.Read<T>(bytes);
    }

    private static byte[] StructToBytes<T>(T value) where T : struct
    {
        var size = Marshal.SizeOf<T>();
        var bytes = new byte[size];
        var ptr = Marshal.AllocHGlobal(size);
        try
        {
            Marshal.StructureToPtr(value, ptr, false);
            Marshal.Copy(ptr, bytes, 0, size);
            return bytes;
        }
        finally
        {
            Marshal.FreeHGlobal(ptr);
        }
    }

    private void DeviceIoControlOrThrow(uint code, byte[]? inBuf, int inLen, byte[]? outBuf, int outLen, out int bytesReturned)
    {
        if (!DeviceIoControl(_handle, code, inBuf, inLen, outBuf, outLen, out bytesReturned, IntPtr.Zero))
            throw new Win32Exception(Marshal.GetLastWin32Error(), $"DeviceIoControl failed: 0x{code:X}");
    }

    private const uint GENERIC_READ = 0x80000000;
    private const uint FILE_SHARE_READ = 0x00000001;
    private const uint FILE_SHARE_WRITE = 0x00000002;
    private const uint OPEN_EXISTING = 3;
    private const uint FILE_ATTRIBUTE_NORMAL = 0x00000080;

    [DllImport("kernel32.dll", SetLastError = true, CharSet = CharSet.Unicode)]
    private static extern SafeFileHandle CreateFile(
        string lpFileName,
        uint dwDesiredAccess,
        uint dwShareMode,
        IntPtr lpSecurityAttributes,
        uint dwCreationDisposition,
        uint dwFlagsAndAttributes,
        IntPtr hTemplateFile);

    [DllImport("kernel32.dll", SetLastError = true)]
    private static extern bool DeviceIoControl(
        SafeFileHandle hDevice,
        uint dwIoControlCode,
        byte[]? lpInBuffer,
        int nInBufferSize,
        byte[]? lpOutBuffer,
        int nOutBufferSize,
        out int lpBytesReturned,
        IntPtr lpOverlapped);
}
