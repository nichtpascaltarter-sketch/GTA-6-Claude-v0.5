# Starting programs so that a time limit really ends them. Every program runs in a Windows job object together with
# everything it starts: when its time is over, or this window is closed, the whole tree ends. What a program leaves
# running after it ended by itself (Unreal's Zen server, for example) may stay.
# Windows PowerShell 5.1: the C# below is C# 5.

if ($env:OS -ne 'Windows_NT') { . (Join-Path $PSScriptRoot '..\tests\process_linux.ps1'); return }   # the cloud side's tests

if (-not ('Bl.Tree' -as [type])) {
    Add-Type -TypeDefinition @'
using System;
using System.Collections.Generic;
using System.ComponentModel;
using System.Runtime.InteropServices;
using System.Text;

namespace Bl
{
    public sealed class Tree : IDisposable
    {
        [StructLayout(LayoutKind.Sequential)]
        struct SecurityAttributes { public int Length; public IntPtr Descriptor; public int Inherit; }
        [StructLayout(LayoutKind.Sequential, CharSet = CharSet.Unicode)]
        struct StartupInfo
        {
            public int Size; public string Reserved; public string Desktop; public string Title;
            public int X, Y, XSize, YSize, XCountChars, YCountChars, FillAttribute, Flags;
            public short ShowWindow, Reserved2; public IntPtr Reserved2Ptr, Input, Output, Error;
        }
        [StructLayout(LayoutKind.Sequential)]
        struct StartupInfoEx { public StartupInfo Info; public IntPtr Attributes; }
        [StructLayout(LayoutKind.Sequential)]
        struct ProcessInformation { public IntPtr Process, Thread; public int ProcessId, ThreadId; }
        [StructLayout(LayoutKind.Sequential)]
        struct BasicLimits
        {
            public long PerProcessTime, PerJobTime; public uint LimitFlags; public UIntPtr MinWorkingSet, MaxWorkingSet;
            public uint ActiveProcessLimit; public UIntPtr Affinity; public uint PriorityClass, SchedulingClass;
        }
        [StructLayout(LayoutKind.Sequential)]
        struct IoCounters { public ulong A, B, C, D, E, F; }
        [StructLayout(LayoutKind.Sequential)]
        struct ExtendedLimits
        {
            public BasicLimits Basic; public IoCounters Io; public UIntPtr ProcessMemory, JobMemory, PeakProcessMemory, PeakJobMemory;
        }

        [DllImport("kernel32.dll", SetLastError = true, CharSet = CharSet.Unicode)]
        static extern bool CreateProcessW(string app, StringBuilder line, IntPtr pa, IntPtr ta, bool inherit, uint flags, IntPtr env,
            string dir, ref StartupInfoEx si, out ProcessInformation pi);
        [DllImport("kernel32.dll", SetLastError = true)]
        static extern bool InitializeProcThreadAttributeList(IntPtr list, int count, int flags, ref IntPtr size);
        [DllImport("kernel32.dll", SetLastError = true)]
        static extern bool UpdateProcThreadAttribute(IntPtr list, uint flags, IntPtr attribute, IntPtr value, IntPtr size, IntPtr previous, IntPtr returned);
        [DllImport("kernel32.dll")]
        static extern void DeleteProcThreadAttributeList(IntPtr list);
        [DllImport("kernel32.dll", SetLastError = true, CharSet = CharSet.Unicode)]
        static extern IntPtr CreateFileW(string name, uint access, uint share, ref SecurityAttributes sa, uint disposition, uint flags, IntPtr template);
        [DllImport("kernel32.dll", SetLastError = true, CharSet = CharSet.Unicode)]
        static extern IntPtr CreateJobObjectW(IntPtr sa, string name);
        [DllImport("kernel32.dll", SetLastError = true)]
        static extern bool SetInformationJobObject(IntPtr job, int infoClass, ref ExtendedLimits info, int size);
        [DllImport("kernel32.dll", SetLastError = true)]
        static extern bool AssignProcessToJobObject(IntPtr job, IntPtr process);
        [DllImport("kernel32.dll", SetLastError = true)]
        static extern bool TerminateJobObject(IntPtr job, uint code);
        [DllImport("kernel32.dll", SetLastError = true)]
        static extern bool TerminateProcess(IntPtr process, uint code);
        [DllImport("kernel32.dll", SetLastError = true)]
        static extern uint ResumeThread(IntPtr thread);
        [DllImport("kernel32.dll", SetLastError = true)]
        static extern uint WaitForSingleObject(IntPtr h, uint ms);
        [DllImport("kernel32.dll", SetLastError = true)]
        static extern bool GetExitCodeProcess(IntPtr process, out uint code);
        [DllImport("kernel32.dll", SetLastError = true)]
        static extern bool CloseHandle(IntPtr h);
        [DllImport("kernel32.dll")]
        static extern uint SetThreadExecutionState(uint flags);

        const uint KillOnClose = 0x2000, Suspended = 0x4, NoWindow = 0x08000000, UnicodeEnvironment = 0x400, ExtendedInfo = 0x00080000;
        static readonly IntPtr Invalid = new IntPtr(-1);
        IntPtr job, process;
        public int Id { get; private set; }

        // The PC does not go to sleep while a job runs, and with `screen` the screen stays on too. No setting changes: it
        // ends with this process, or with false.
        public static void KeepAwake(bool on, bool screen) { SetThreadExecutionState(!on ? 0x80000000u : screen ? 0x80000003u : 0x80000001u); }

        // One command line argument, quoted by the rules C programs read them by
        public static string Quote(string a)
        {
            if (a.Length > 0 && a.IndexOfAny(new[] { ' ', '\t', '"', '\n' }) < 0) return a;
            var b = new StringBuilder("\"");
            int slashes = 0;
            foreach (char c in a)
            {
                if (c == '\\') { slashes++; continue; }
                if (c == '"') { b.Append('\\', slashes * 2 + 1); b.Append('"'); }
                else { b.Append('\\', slashes); b.Append(c); }
                slashes = 0;
            }
            b.Append('\\', slashes * 2);
            return b.Append('"').ToString();
        }

        static IntPtr EnvironmentBlock(IDictionary<string, string> extra)
        {
            var all = new SortedDictionary<string, string>(StringComparer.OrdinalIgnoreCase);
            foreach (System.Collections.DictionaryEntry e in Environment.GetEnvironmentVariables()) all[(string)e.Key] = (string)e.Value;
            if (extra != null)
                foreach (var e in extra) { if (String.IsNullOrEmpty(e.Value)) all.Remove(e.Key); else all[e.Key] = e.Value; }
            var b = new StringBuilder();
            foreach (var e in all) b.Append(e.Key).Append('=').Append(e.Value).Append('\0');
            b.Append('\0');
            return Marshal.StringToHGlobalUni(b.ToString());
        }

        static ExtendedLimits Limits(uint flags) { var l = new ExtendedLimits(); l.Basic.LimitFlags = flags; return l; }

        // line: the whole command line, the program first and quoted. output: a file that takes both output streams.
        public Tree(string line, string dir, string output, IDictionary<string, string> extra)
        {
            var sa = new SecurityAttributes(); sa.Length = Marshal.SizeOf(typeof(SecurityAttributes)); sa.Inherit = 1;
            IntPtr outFile = CreateFileW(output, 4 /* append */, 3 /* read, write */, ref sa, 4 /* open always */, 0x80, IntPtr.Zero);
            if (outFile == Invalid) throw new Win32Exception(Marshal.GetLastWin32Error(), "cannot write " + output);
            IntPtr input = CreateFileW("NUL", 0x80000000, 3, ref sa, 3, 0, IntPtr.Zero), env = IntPtr.Zero;
            IntPtr attributes = IntPtr.Zero, handles = IntPtr.Zero;
            try
            {
                job = CreateJobObjectW(IntPtr.Zero, null);
                var limits = Limits(KillOnClose);
                if (job == IntPtr.Zero || !SetInformationJobObject(job, 9, ref limits, Marshal.SizeOf(typeof(ExtendedLimits))))
                    throw new Win32Exception(Marshal.GetLastWin32Error(), "cannot make a job object");
                var si = new StartupInfoEx(); si.Info.Size = Marshal.SizeOf(typeof(StartupInfoEx)); si.Info.Flags = 0x100;
                si.Info.Input = input; si.Info.Output = outFile; si.Info.Error = outFile;
                // The program gets these two handles and no others: a server it leaves running (Unreal's Zen) must not keep a
                // pipe open that this program's own caller waits on
                IntPtr size = IntPtr.Zero;
                InitializeProcThreadAttributeList(IntPtr.Zero, 1, 0, ref size);
                attributes = Marshal.AllocHGlobal(size);
                handles = Marshal.AllocHGlobal(2 * IntPtr.Size);
                Marshal.WriteIntPtr(handles, 0, outFile); Marshal.WriteIntPtr(handles, IntPtr.Size, input);
                if (!InitializeProcThreadAttributeList(attributes, 1, 0, ref size) ||
                    !UpdateProcThreadAttribute(attributes, 0, new IntPtr(0x20002), handles, new IntPtr(2 * IntPtr.Size), IntPtr.Zero, IntPtr.Zero))
                    throw new Win32Exception(Marshal.GetLastWin32Error(), "cannot choose the handles");
                si.Attributes = attributes;
                env = EnvironmentBlock(extra);
                ProcessInformation pi;
                if (!CreateProcessW(null, new StringBuilder(line, line.Length + 2), IntPtr.Zero, IntPtr.Zero, true,
                        Suspended | NoWindow | UnicodeEnvironment | ExtendedInfo, env, dir, ref si, out pi))
                    throw new Win32Exception(Marshal.GetLastWin32Error(), "cannot start " + line);
                process = pi.Process; Id = pi.ProcessId;
                bool inJob = AssignProcessToJobObject(job, process);
                int error = Marshal.GetLastWin32Error();
                if (inJob) ResumeThread(pi.Thread); else TerminateProcess(process, 1);
                CloseHandle(pi.Thread);
                if (!inJob) throw new Win32Exception(error, "cannot put the program into its job object");
            }
            finally
            {
                CloseHandle(outFile);
                if (input != Invalid) CloseHandle(input);
                if (env != IntPtr.Zero) Marshal.FreeHGlobal(env);
                if (attributes != IntPtr.Zero) { DeleteProcThreadAttributeList(attributes); Marshal.FreeHGlobal(attributes); }
                if (handles != IntPtr.Zero) Marshal.FreeHGlobal(handles);
            }
        }

        public bool Wait(int ms) { return WaitForSingleObject(process, (uint)ms) == 0; }
        public int ExitCode { get { uint c; return GetExitCodeProcess(process, out c) ? unchecked((int)c) : -1; } }
        // Ends the program and everything it started
        public void Kill() { if (job != IntPtr.Zero) { TerminateJobObject(job, 1); WaitForSingleObject(process, 10000); } }
        // The program ended by itself: what it left running may go on
        public void Release()
        {
            if (job == IntPtr.Zero) return;
            var none = Limits(0);
            SetInformationJobObject(job, 9, ref none, Marshal.SizeOf(typeof(ExtendedLimits)));
            Close();
        }
        void Close()
        {
            if (job != IntPtr.Zero) CloseHandle(job);
            if (process != IntPtr.Zero) CloseHandle(process);
            job = process = IntPtr.Zero;
        }
        public void Dispose() { Close(); GC.SuppressFinalize(this); }
        ~Tree() { Close(); }
    }
}
'@
}

function Join-CommandLine {
    # A program and its arguments as one command line
    param([Parameter(Mandatory)][string]$Program, [string[]]$Arguments = @())
    (@($Program) + @($Arguments) | ForEach-Object { [Bl.Tree]::Quote($_) }) -join ' '
}

function Invoke-Program {
    # Runs a program and waits. Both output streams go to -Log (appended). Ends the whole process tree after -Seconds.
    # Returns ExitCode, TimedOut, Seconds. A program that cannot start is an error (a throw).
    param(
        [Parameter(Mandatory, ParameterSetName = 'Program')][string]$Program,
        [Parameter(ParameterSetName = 'Program')][string[]]$Arguments = @(),
        [Parameter(Mandatory, ParameterSetName = 'Line')][string]$Line,    # the whole command line as Windows gets it
        [Parameter(Mandatory)][string]$Log,
        [Parameter(Mandatory)][int]$Seconds,
        [string]$Directory = (Get-Location).Path,
        [hashtable]$Environment = @{},    # an empty value takes the variable away
        [scriptblock]$Watch    # called every second with the time since the start; returning $false ends the program
    )
    $extra = New-Object 'System.Collections.Generic.Dictionary[string,string]'
    foreach ($k in $Environment.Keys) { $extra[$k] = $Environment[$k] }
    if ($Program) { $Line = Join-CommandLine $Program $Arguments }
    $clock = [Diagnostics.Stopwatch]::StartNew()
    $tree = New-Object Bl.Tree $Line, $Directory, $Log, $extra
    $timedOut = $false
    try {
        while (-not $tree.Wait(1000)) {
            if ($clock.Elapsed.TotalSeconds -ge $Seconds) { $timedOut = $true; break }
            if ($Watch -and ((& $Watch $clock.Elapsed.TotalSeconds) -eq $false)) { $timedOut = $true; break }
        }
        if ($timedOut) { $tree.Kill() }
        $code = $tree.ExitCode
        if (-not $timedOut) { $tree.Release() }
    } finally {
        $tree.Dispose()    # an error or Ctrl+C: the job object closes and ends everything
    }
    [pscustomobject]@{ ExitCode = $code; TimedOut = $timedOut; Seconds = [math]::Round($clock.Elapsed.TotalSeconds, 1) }
}

function Set-KeepAwake { param([bool]$On, [switch]$Screen) [Bl.Tree]::KeepAwake($On, [bool]$Screen) }
