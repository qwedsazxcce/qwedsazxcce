using System;
using System.Collections.Generic;
using System.Drawing;
using System.IO;
using System.Runtime.InteropServices;
using System.Security.Cryptography;
using System.Text;
using System.Text.RegularExpressions;
using System.Windows.Forms;
using Microsoft.Win32;

namespace FineReaderPatch1264
{
    public class PatchPoint
    {
        public int Index;
        public uint Rva;
        public byte[] Pattern;
        public int Offset;
        public byte[] Replacement;
        public byte[] Verify;
        public int VerifyOffset;
        public string Note;
        public PatchPoint(int index, uint rva, string pattern, int offset, string replacement, string verify, int verifyOffset, string note)
        {
            Index = index; Rva = rva; Pattern = Hex(pattern); Offset = offset;
            Replacement = Hex(replacement); Verify = Hex(verify); VerifyOffset = verifyOffset; Note = note;
        }
        public static byte[] Hex(string s)
        {
            byte[] b = new byte[s.Length / 2];
            for (int i = 0; i < b.Length; i++) b[i] = Convert.ToByte(s.Substring(i * 2, 2), 16);
            return b;
        }
    }

    public class TargetFile
    {
        public string Name;
        public string Group;
        public long Size;
        public string Md5;
        public string Version;
        public PatchPoint[] Points;
        public TargetFile(string name, string group, long size, string md5, string version, PatchPoint[] points)
        {
            Name = name; Group = group; Size = size; Md5 = md5; Version = version; Points = points;
        }
    }

    public class Logger
    {
        private TextBox box;
        private StringBuilder fileLog = new StringBuilder();
        private bool toConsole;
        public Logger(TextBox b, bool console)
        {
            box = b; toConsole = console;
            if (console) { AttachConsole(-1); }
        }
        [DllImport("kernel32.dll")]
        private static extern bool AttachConsole(int dwProcessId);
        public void Clear()
        {
            fileLog.Length = 0;
            if (box != null) box.Text = "";
        }
        public string Text { get { return fileLog.ToString(); } }
        public void Write(string s)
        {
            fileLog.Append(s);
            if (box != null)
            {
                box.AppendText(s);
                box.SelectionStart = box.TextLength;
                box.ScrollToCaret();
                Application.DoEvents();
            }
            if (toConsole)
            {
                try { Console.Out.Write(s); Console.Out.Flush(); } catch { }
            }
        }
        public void Line(string s) { Write(s + "\r\n"); }
    }

    public static class Patcher
    {
        public const string ToolVersion = "16.2026.12.64-v2";
        public static TargetFile[] Files = new TargetFile[] {
            new TargetFile("FineReader.exe", "txlkW0XjoG", 8009032, "8a0f35d0766741440afe7d7b4d99beff", "16.2026.12.64", new PatchPoint[] {
                new PatchPoint(0, 0xbdae3, "c0024883f80e75ddb001488b5c2440488b74", 8, "30c0", "c0024883f80e75dd30c0488b5c2440488b74", 8, ""),
                new PatchPoint(1, 0xbdb26, "83f803488b7424480f95c04883c4305fc3cc48", 8, "30c090", "83f803488b74244830c0904883c4305fc3cc48", 8, "新版 setne 拆到 epilogue 前，改为在 setne 处 xor al,al"),
                new PatchPoint(2, 0x362a7e, "ffffff15d2b3170084c0750a448bcfe8b6ffffff", 8, "90909090", "ffffff15d2b3170090909090448bcfe8b6ffffff", 8, "12.64 仅改地址/指令位移，已重新定位"),
                new PatchPoint(3, 0x3915b7, "b65010e899f2ffff84c00f94c04883c4205bc3b001", 8, "30c0909090", "b65010e899f2ffff30c09090904883c4205bc3b001", 8, ""),
                new PatchPoint(4, 0x3a64b0, "40534883ec30488bd9e812c5010084c00f85cf000000488b", 0, "b801000000c3", "b801000000c3488bd9e812c5010084c00f85cf000000488b", 0, "函数入口桩（恒返回 true，合并原 idx 4,5）"),
                new PatchPoint(5, 0x3a6bd0, "485f5e5d5bc3cccc48895c2420574883ec30488bd94885c9", 8, "b8ffffff7fc39090", "485f5e5d5bc3ccccb8ffffff7fc39090ec30488bd94885c9", 8, "函数入口桩"),
                new PatchPoint(6, 0x3a69f0, "584883c4305fc3cc40535556574883ec48488b5108488d", 8, "b8ffffff7fc390", "584883c4305fc3ccb8ffffff7fc390ec48488b5108488d", 8, "函数入口桩"),
                new PatchPoint(7, 0x3a6f00, "83c4485f5e5d5bc348895c2418574883ec30488bd94885c97527", 8, "b8ffffff7fc390909090", "83c4485f5e5d5bc3b8ffffff7fc390909090488bd94885c97527", 8, "函数入口桩"),
                new PatchPoint(8, 0x3a7030, "5fc3cccccccccccccccccccccccccccc405355565741564883ec404533f6418bfe488b5108488d", 16, "b8ffffff7fc390", "ccccccccccccccccb8ffffff7fc3904883ec404533f641", 8, "函数入口桩"),
                new PatchPoint(9, 0x3a7310, "5fc3cccccccccccc48895c2410574883ec30410fb6f8488b01ff50", 8, "b801000000ba01000000c3", "5fc3ccccccccccccb801000000ba01000000c30fb6f8488b01ff50", 8, "函数入口桩"),
                new PatchPoint(10, 0x3a880f, "8d4d48ff15185413004c8b4540eb034032ff4d85c074334c897d40498b4008486348", 16, "b701", "004c8b4540eb0340b7014d85c074334c897d", 8, "12.64 仅改地址/指令位移，已重新定位"),
                new PatchPoint(11, 0x3a90c0, "b701e977ffffffcccccccccccccccccc48895c240855565741564157488bec4883ec404c8b", 16, "31c0c39090", "cccccccccccccccc31c0c390905556574156415748", 8, "函数入口桩"),
                new PatchPoint(12, 0x3a9420, "40534883ec30488bd9488b4908488b01ff501883f80d0f87", 0, "b801000000c3", "b801000000c3488bd9488b4908488b01ff501883f80d0f87", 0, "函数入口桩（恒返回 true，合并原 idx 13,14,15,16,17）"),
                new PatchPoint(13, 0x3a964c, "8b01418bd0ff5008400fb6c74883c4385f5bc3b0", 8, "9090b001", "8b01418bd0ff50089090b0014883c4385f5bc3b0", 8, ""),
                new PatchPoint(14, 0x3c4c80, "00415e5f5e5b5dc348895c24084889742410574883ec304883", 8, "31c0b001c390909090", "00415e5f5e5b5dc331c0b001c39090909010574883ec304883", 8, "函数入口桩"),
                new PatchPoint(15, 0x3c4ee0, "5f5e5b5dc3cccccc40555356574154415541564157488dac24", 8, "31c0b001c390909090", "5f5e5b5dc3cccccc31c0b001c39090909041564157488dac24", 8, "函数入口桩"),
            }),
            new TargetFile("productlicensing.dll", "bJkkYvL2j9", 2724680, "40fd60008bdf98f43e3983c3dd0d1f1e", "4.2026.11.1", new PatchPoint[] {
                new PatchPoint(0, 0xb456, "28c340534883ec3048833900488bd97536c7442428000000", 8, "90909090488bd9eb", "28c340534883ec3090909090488bd9eb36c7442428000000", 8, ""),
                new PatchPoint(1, 0xf86b0, "cccccccccccccccc40534883ec50488bd9488b01ff50", 8, "4831c0c39090", "cccccccccccccccc4831c0c39090488bd9488b01ff50", 8, "函数入口桩"),
                new PatchPoint(2, 0x1035bb, "4c2430e8f54800000fb6d8488d4c2430e8b848", 8, "b30190", "4c2430e8f5480000b30190488d4c2430e8b848", 8, ""),
                new PatchPoint(3, 0x10ace2, "8b00488bd7488bc841ff501890488d4c2458e8af", 8, "90909090", "8b00488bd7488bc89090909090488d4c2458e8af", 8, ""),
                new PatchPoint(4, 0x10b8b8, "05e81acf0500ffd085c07417bad49ba138488d", 8, "31c0eb", "05e81acf0500ffd031c0eb17bad49ba138488d", 8, ""),
                new PatchPoint(5, 0x10d240, "cccccccccccccccc40554883ec20488be9488b491848", 8, "4831c0c39090", "cccccccccccccccc4831c0c39090488be9488b491848", 8, "函数入口桩"),
                new PatchPoint(6, 0x120600, "cccccccccccccccc40535556574883ec388bfa48", 8, "31c0c390", "cccccccccccccccc31c0c390574883ec388bfa48", 8, "函数入口桩"),
                new PatchPoint(7, 0x1217dd, "d2744783ea01743983fa01742dc7442428000000", 8, "909090eb", "d2744783ea017439909090eb2dc7442428000000", 8, ""),
                new PatchPoint(8, 0x12180f, "32c04883c438c30fb64119", 0, "b0014883c438c3b0019090", "33c9ff15e1f20c00b0014883c438c3b00190904883c438c3b00148", 8, ""),
                new PatchPoint(9, 0x1284dd, "20488b5128488bd9837a0400741f4883c20c4c8d0d", 8, "90909090eb", "20488b5128488bd990909090eb1f4883c20c4c8d0d", 8, ""),
                new PatchPoint(10, 0x129d66, "ff90d000000084c07464488d4c2458e8be", 8, "eb", "ff90d000000084c0eb64488d4c2458e8be", 8, ""),
                new PatchPoint(11, 0x12c187, "30e8bbf2edff84c07412488bcaff1576490c", 8, "9090", "30e8bbf2edff84c09090488bcaff1576490c", 8, ""),
                new PatchPoint(12, 0x12c1a2, "c3498d5060488b02837804007412488bcbff15ff480c", 8, "909090909090", "c3498d5060488b02909090909090488bcbff15ff480c", 8, ""),
                new PatchPoint(13, 0x12e688, "3001000000488b03837804007540488d4c2460e818", 8, "90909090eb", "3001000000488b0390909090eb40488d4c2460e818", 8, ""),
                new PatchPoint(14, 0x12eba5, "24880000004885f6747148895c2478498b", 8, "eb", "24880000004885f6eb7148895c2478498b", 8, ""),
                new PatchPoint(15, 0x15daa0, "e951feffffcccccccccccccccccccccc4055535657415441564157488bec4883ec604c8b", 16, "4831c0c3", "cccccccccccccccc4831c0c35741544156415748", 8, "函数入口桩"),
                new PatchPoint(16, 0x166180, "cccccccccccccccc48895c2408574883ec20488d0d", 8, "c390909090", "ccccccccccccccccc390909090574883ec20488d0d", 8, "函数入口桩"),
                new PatchPoint(17, 0x166280, "cccccccccccccccc4883ec4841b80a0000008bd1", 8, "c3909090", "ccccccccccccccccc390909041b80a0000008bd1", 8, "函数入口桩"),
                new PatchPoint(18, 0x14b8ac, "00488901488b51f0e80f01000090488bc34883c420", 8, "9090909090", "00488901488b51f0909090909090488bc34883c420", 8, "F1: call 位移变化，仍 NOP 掉内存管理器安装"),
                new PatchPoint(19, 0x1bebb4, "ff5008837c2470007f2dc744242800000000c74424207400", 8, "eb", "ff5008837c247000eb2dc744242800000000c74424207400", 8, "HotFolder 任务完成后许可模块以 0 计数调用内部方法触发 LicensePackageImpl.cpp:116 InternalError，改为不触发断言继续执行"),
            }),
            new TargetFile("finereaderocr.exe", "XwwkQLNx9t", 4290376, "349f0e8af33248913495386c26cec6d0", "16.2026.12.64", new PatchPoint[] {
                new PatchPoint(0, 0x100129, "4183ffff0f8486030000", 0, "90909090909090909090", "4489bc24c00000009090909090909090909049397e487529897c", 8, ""),
                new PatchPoint(1, 0x1069b3, "c0024883f80e75ddb001488b5c2440488b74", 8, "30c0", "c0024883f80e75dd30c0488b5c2440488b74", 8, ""),
                new PatchPoint(2, 0x1069f6, "83f803488b7424480f95c04883c4305fc3cc48", 8, "30c090", "83f803488b74244830c0904883c4305fc3cc48", 8, "新版 setne 拆到 epilogue 前，改为在 setne 处 xor al,al"),
                new PatchPoint(3, 0x165485, "c7d71100418d47fc83f8010f870d010000488b5f0848393375", 8, "909090909090909090", "c7d71100418d47fc909090909090909090488b5f0848393375", 8, "12.64 仅改地址/指令位移，已重新定位"),
                new PatchPoint(4, 0x165541, "4883f90d0f84c8010000", 0, "90909090e9c901000090", "4802751a4883c10290909090e9c9010000900fb7444a0c66413b", 8, "je->jmp，按新版位移重算 rel32"),
                new PatchPoint(5, 0x165575, "66413b04480f8578010000", 0, "9090909090e97901000090", "0000000fb7444a0c9090909090e979010000900fb7444a0e66413b", 8, "jne->jmp，按新版位移重算 rel32"),
                new PatchPoint(6, 0x16570a, "83f8030f8588feffff", 0, "909090909090909090", "8b10488bc8ff5218909090909090909090488d153653170048", 8, ""),
                new PatchPoint(7, 0x1de247, "b65010e899f2ffff84c00f94c04883c4205bc3b0", 8, "90909030", "b65010e899f2ffff90909030c04883c4205bc3b0", 8, ""),
                new PatchPoint(8, 0x1e71e0, "40534883ec30488bd9e8a2b7010084c00f85cf000000488b", 0, "b801000000c3", "b801000000c3488bd9e8a2b7010084c00f85cf000000488b", 0, "函数入口桩（恒返回 true，合并原 idx 8,9）"),
                new PatchPoint(9, 0x1e8040, "5fc3cccccccccccc48895c2410574883ec30410fb6f8488b01ff50", 8, "ba01000000b801000000c3", "5fc3ccccccccccccba01000000b801000000c30fb6f8488b01ff50", 8, "函数入口桩"),
                new PatchPoint(10, 0x1e953f, "8d4d48ff15209709004c8b4540eb034032ff4d85c074334c897d40498b4008486348", 16, "b701", "004c8b4540eb0340b7014d85c074334c897d", 8, "12.64 仅改地址/指令位移，已重新定位"),
                new PatchPoint(11, 0x1e9df0, "b701e977ffffffcccccccccccccccccc48895c240855565741564157488bec4883ec404c", 16, "31c0c390", "cccccccccccccccc31c0c3900855565741564157", 8, "函数入口桩"),
                new PatchPoint(12, 0x1ea150, "40534883ec30488bd9488b4908488b01ff501883f80d0f87", 0, "b801000000c3", "b801000000c3488bd9488b4908488b01ff501883f80d0f87", 0, "函数入口桩（恒返回 true，合并原 idx 13,14,15,16,17）"),
                new PatchPoint(13, 0x1ea37c, "8b01418bd0ff5008400fb6c74883c4385f5bc3b0", 8, "b0019090", "8b01418bd0ff5008b00190904883c4385f5bc3b0", 8, ""),
                new PatchPoint(14, 0x1ea46e, "33c9ff15da87090032c04883c4385f5bc390", 8, "b001", "33c9ff15da870900b0014883c4385f5bc390", 8, "12.64 仅改地址/指令位移，已重新定位"),
                new PatchPoint(15, 0x1ea68c, "85db400f9fc7", 0, "90909040b701", "3bfb0f8c24ffffff90909040b70183eb01784d660f1f", 8, "test 的寄存器由 eax 变 ebx，补丁字节不变"),
                new PatchPoint(16, 0x1ea711, "5f415e5f5e5dc34032ff8b5df0e977ffffff", 8, "b701", "5f415e5f5e5dc340b7018b5df0e977ffffff", 8, ""),
                new PatchPoint(17, 0x204c40, "00415e5f5e5b5dc348895c24084889742410574883ec304883", 8, "31c0b001c390909090", "00415e5f5e5b5dc331c0b001c39090909010574883ec304883", 8, "函数入口桩"),
                new PatchPoint(18, 0x204ea0, "5f5e5b5dc3cccccc40555356574154415541564157488dac24", 8, "31c0b001c390909090", "5f5e5b5dc3cccccc31c0b001c39090909041564157488dac24", 8, "函数入口桩"),
            }),
            new TargetFile("HotFolder.exe", "qTHkicZUbD", 2167624, "ed7668b4521012838c5522b211280e81", "16.2026.12.64", new PatchPoint[] {
                new PatchPoint(0, 0x5c897, "b65010e879f2ffff84c00f94c04883c4205bc3b001", 8, "30c0909090", "b65010e879f2ffff30c09090904883c4205bc3b001", 8, ""),
                new PatchPoint(1, 0x66c70, "40534883ec30488bd9e8c2bb010084c00f85cf000000488b", 0, "b801000000c3", "b801000000c3488bd9e8c2bb010084c00f85cf000000488b", 0, "函数入口桩（恒返回 true，合并原 idx 1,2）"),
                new PatchPoint(2, 0x67390, "485f5e5d5bc3cccc48895c2420574883ec30488bd94885c9", 8, "b8ffffff7fc39090", "485f5e5d5bc3ccccb8ffffff7fc39090ec30488bd94885c9", 8, "函数入口桩"),
                new PatchPoint(3, 0x671b0, "584883c4305fc3cc40535556574883ec48488b5108488d", 8, "b8ffffff7fc390", "584883c4305fc3ccb8ffffff7fc390ec48488b5108488d", 8, "函数入口桩"),
                new PatchPoint(4, 0x676c0, "83c4485f5e5d5bc348895c2418574883ec30488bd94885c97527", 8, "b8ffffff7fc390909090", "83c4485f5e5d5bc3b8ffffff7fc390909090488bd94885c97527", 8, "函数入口桩"),
                new PatchPoint(5, 0x677f0, "cccccccccccccccc405355565741564883ec404533f641", 8, "b8ffffff7fc390", "ccccccccccccccccb8ffffff7fc3904883ec404533f641", 8, "函数入口桩"),
                new PatchPoint(6, 0x67ad0, "5fc3cccccccccccc48895c2410574883ec30410fb6f8488b01ff50", 8, "ba01000000b801000000c3", "5fc3ccccccccccccba01000000b801000000c30fb6f8488b01ff50", 8, "函数入口桩"),
                new PatchPoint(7, 0x67f0e, "15edf70b009041b801000000488d542438488bcb", 8, "ffffff7f", "15edf70b009041b8ffffff7f488d542438488bcb", 8, ""),
                new PatchPoint(8, 0x6802a, "4885db0f84eb0000", 0, "eb53909090909090", "0000ff15c6f60b00eb5390909090909000488b03488bcbff", 8, "跳转块位置变化，短跳位移改为 0x53"),
                new PatchPoint(9, 0x68fcf, "8d4d48ff1528e70b004c8b4540eb034032ff4d85c074334c897d40498b4008486348", 16, "b701", "004c8b4540eb0340b7014d85c074334c897d", 8, ""),
                new PatchPoint(10, 0x69880, "b701e977ffffffcccccccccccccccccc48895c240855565741564157488bec4883ec404c", 16, "31c0c390", "cccccccccccccccc31c0c3900855565741564157", 8, "函数入口桩"),
                new PatchPoint(11, 0x69be0, "40534883ec30488bd9488b4908488b01ff501883f80d0f87", 0, "b801000000c3", "b801000000c3488bd9488b4908488b01ff501883f80d0f87", 0, "函数入口桩（恒返回 true，合并原 idx 12,13,14,15,16）"),
                new PatchPoint(12, 0x69e0c, "8b01418bd0ff5008400fb6c74883c4385f5bc3b0", 8, "9090b001", "8b01418bd0ff50089090b0014883c4385f5bc3b0", 8, ""),
                new PatchPoint(13, 0x69efe, "33c9ff150ad80b0032c04883c4385f5bc390", 8, "b001", "33c9ff150ad80b00b0014883c4385f5bc390", 8, ""),
                new PatchPoint(14, 0x84af0, "00415e5f5e5b5dc348895c24084889742410574883ec304883", 8, "31c0b001c390909090", "00415e5f5e5b5dc331c0b001c39090909010574883ec304883", 8, "函数入口桩"),
                new PatchPoint(15, 0x84d50, "5f5e5b5dc3cccccc40555356574154415541564157488dac24", 8, "31c0b001c390909090", "5f5e5b5dc3cccccc31c0b001c39090909041564157488dac24", 8, "函数入口桩"),
            }),
            new TargetFile("comparator.exe", "WRek9qxGw9", 2727752, "e5cc4171b8cf8607b0fd1d29f30136b4", "16.2026.12.64", new PatchPoint[] {
                new PatchPoint(0, 0xa4da7, "b65010e889f2ffff84c00f94c04883c4205bc3b001", 8, "30c0909090", "b65010e889f2ffff30c09090904883c4205bc3b001", 8, ""),
                new PatchPoint(1, 0xae300, "40534883ec30488bd9e8b2ba010084c00f85cf000000488b", 0, "b801000000c3", "b801000000c3488bd9e8b2ba010084c00f85cf000000488b", 0, "函数入口桩（恒返回 true，合并原 idx 1,2）"),
                new PatchPoint(2, 0xae730, "205bc3cccccccccc48895c2420574883ec30488bd9488d", 8, "b8ffffff7fc390", "205bc3ccccccccccb8ffffff7fc39083ec30488bd9488d", 8, "函数入口桩"),
                new PatchPoint(3, 0xae840, "584883c4305fc3cc40535556574883ec48488b5108488d", 8, "b8ffffff7fc390", "584883c4305fc3ccb8ffffff7fc390ec48488b5108488d", 8, "函数入口桩"),
                new PatchPoint(4, 0xaea20, "485f5e5d5bc3cccc48895c2420574883ec30488bd94885c9", 8, "b8ffffff7fc39090", "485f5e5d5bc3ccccb8ffffff7fc39090ec30488bd94885c9", 8, "函数入口桩"),
                new PatchPoint(5, 0xaed50, "83c4485f5e5d5bc348895c2418574883ec30488bd94885c97527", 8, "b8ffffff7fc390909090", "83c4485f5e5d5bc3b8ffffff7fc390909090488bd94885c97527", 8, "函数入口桩"),
                new PatchPoint(6, 0xaee80, "cccccccccccccccc405355565741564883ec404533f641", 8, "b8ffffff7fc390", "ccccccccccccccccb8ffffff7fc3904883ec404533f641", 8, "函数入口桩"),
                new PatchPoint(7, 0xb065f, "8d4d48ff1528e70c004c8b4540eb034032ff4d85c074334c897d40498b4008486348", 16, "b701", "004c8b4540eb0340b7014d85c074334c897d", 8, "12.64 仅改地址/指令位移，已重新定位"),
                new PatchPoint(8, 0xb0f10, "b701e977ffffffcccccccccccccccccc48895c240855565741564157488bec4883ec404c8b", 16, "31c0c39090", "cccccccccccccccc31c0c390905556574156415748", 8, "函数入口桩"),
                new PatchPoint(9, 0xb12ed, "488bcbe8c3dfffff85c00f94c04883c4305bc3ba03", 8, "909090b001", "488bcbe8c3dfffff909090b0014883c4305bc3ba03", 8, ""),
                new PatchPoint(10, 0xb1305, "488bcbe8abdfffff85c00f94c04883c4305bc3ba02", 8, "909090b001", "488bcbe8abdfffff909090b0014883c4305bc3ba02", 8, ""),
                new PatchPoint(11, 0xb131d, "488bcbe893dfffff85c00f94c04883c4305bc3c744", 8, "909090b001", "488bcbe893dfffff909090b0014883c4305bc3c744", 8, ""),
                new PatchPoint(12, 0xb1355, "33c9ff1513da0c0032c04883c4305bc30f1f", 8, "b001", "33c9ff1513da0c00b0014883c4305bc30f1f", 8, "12.64 仅改地址/指令位移，已重新定位"),
                new PatchPoint(13, 0xb149c, "8b01418bd0ff5008400fb6c74883c4385f5bc3b0", 8, "b0019090", "8b01418bd0ff5008b00190904883c4385f5bc3b0", 8, ""),
                new PatchPoint(14, 0xb158e, "33c9ff15dad70c0032c04883c4385f5bc390", 8, "b001", "33c9ff15dad70c00b0014883c4385f5bc390", 8, "12.64 仅改地址/指令位移，已重新定位"),
                new PatchPoint(15, 0xcc070, "00415e5f5e5b5dc348895c24084889742410574883ec304883", 8, "31c0b001c390909090", "00415e5f5e5b5dc331c0b001c39090909010574883ec304883", 8, "函数入口桩"),
                new PatchPoint(16, 0xcc2d0, "5f5e5b5dc3cccccc40555356574154415541564157488dac24", 8, "31c0b001c390909090", "5f5e5b5dc3cccccc31c0b001c39090909041564157488dac24", 8, "函数入口桩"),
                new PatchPoint(17, 0x2dff0, "ba05000000488bc841ff91000100008883f8050000ff15ed", 8, "b0019090909090", "ba05000000488bc8b00190909090908883f8050000ff15ed", 8, "强制启用 Extended CLI 功能标志，修复 /saveFile 与 /saveMode 被忽略"),
            }),
            new TargetFile("screenshotreader.exe", "vmpkruDrLQ", 3152712, "375affe8653f658e77725400a3c14108", "16.2026.12.64", new PatchPoint[] {
                new PatchPoint(0, 0x369e7, "b65010e879f2ffff84c00f94c04883c4205bc3b0", 8, "90909030", "b65010e879f2ffff90909030c04883c4205bc3b0", 8, ""),
                new PatchPoint(1, 0x3f220, "40534883ec30488bd9e852ba010084c00f85cf000000488b", 0, "b801000000c3", "b801000000c3488bd9e852ba010084c00f85cf000000488b", 0, "函数入口桩（恒返回 true，合并原 idx 1,2）"),
                new PatchPoint(2, 0x3f940, "485f5e5d5bc3cccc48895c2420574883ec30488bd94885c9", 8, "b8ffffff7fc39090", "485f5e5d5bc3ccccb8ffffff7fc39090ec30488bd94885c9", 8, "函数入口桩"),
                new PatchPoint(3, 0x3f760, "584883c4305fc3cc40535556574883ec48488b5108488d", 8, "b8ffffff7fc390", "584883c4305fc3ccb8ffffff7fc390ec48488b5108488d", 8, "函数入口桩"),
                new PatchPoint(4, 0x3fc70, "83c4485f5e5d5bc348895c2418574883ec30488bd94885c97527", 8, "b8ffffff7fc390909090", "83c4485f5e5d5bc3b8ffffff7fc390909090488bd94885c97527", 8, "函数入口桩"),
                new PatchPoint(5, 0x3fda0, "cccccccccccccccc405355565741564883ec404533f641", 8, "b8ffffff7fc390", "ccccccccccccccccb8ffffff7fc3904883ec404533f641", 8, "函数入口桩"),
                new PatchPoint(6, 0x40080, "5fc3cccccccccccc48895c2410574883ec30410fb6f8488b01ff50", 8, "ba01000000b801000000c3", "5fc3ccccccccccccba01000000b801000000c30fb6f8488b01ff50", 8, "函数入口桩"),
                new PatchPoint(7, 0x4157f, "8d4d48ff15e8d906004c8b4540eb034032ff4d85c074334c897d40498b4008486348", 16, "b701", "004c8b4540eb0340b7014d85c074334c897d", 8, ""),
                new PatchPoint(8, 0x41e30, "b701e977ffffffcccccccccccccccccc48895c240855565741564157488bec4883ec404c", 16, "31c0c390", "cccccccccccccccc31c0c3900855565741564157", 8, "函数入口桩"),
                new PatchPoint(9, 0x42190, "40534883ec30488bd9488b4908488b01ff501883f80d0f87", 0, "b801000000c3", "b801000000c3488bd9488b4908488b01ff501883f80d0f87", 0, "函数入口桩（恒返回 true，合并原 idx 10,11,12,13,14）"),
                new PatchPoint(10, 0x423bc, "8b01418bd0ff5008400fb6c74883c4385f5bc3b0", 8, "9090b001", "8b01418bd0ff50089090b0014883c4385f5bc3b0", 8, ""),
                new PatchPoint(11, 0x424ae, "33c9ff159aca060032c04883c4385f5bc390", 8, "b001", "33c9ff159aca0600b0014883c4385f5bc390", 8, ""),
                new PatchPoint(12, 0x5cf30, "00415e5f5e5b5dc348895c24084889742410574883ec304883", 8, "31c0b001c390909090", "00415e5f5e5b5dc331c0b001c39090909010574883ec304883", 8, "函数入口桩"),
                new PatchPoint(13, 0x5d190, "5f5e5b5dc3cccccc40555356574154415541564157488dac24", 8, "31c0b001c390909090", "5f5e5b5dc3cccccc31c0b001c39090909041564157488dac24", 8, "函数入口桩"),
            }),
            new TargetFile("fineobj.dll", "QTnkHbei2H", 825672, "f2bf49933a1eec5197339fe37edf797b", "16.4.65.0", new PatchPoint[] {
                new PatchPoint(0, 0x14a49, "eee8c91f010084c07524488d0d1ea80a00", 8, "eb", "eee8c91f010084c0eb24488d0d1ea80a00", 8, ""),
                new PatchPoint(1, 0x28cfb, "28e817ddffff84c0751c41b9101000004c", 8, "eb", "28e817ddffff84c0eb1c41b9101000004c", 8, ""),
                new PatchPoint(2, 0x29e1f, "e8e41e000083f8ff7520488d570c4c8d0d", 8, "eb", "e8e41e000083f8ffeb20488d570c4c8d0d", 8, ""),
                new PatchPoint(3, 0x29e84, "e8afc3ffff4885c0753dff15043605008b", 8, "eb", "e8afc3ffff4885c0eb3dff15043605008b", 8, ""),
                new PatchPoint(4, 0x29ede, "1800008bf883f8ff752a4489642428c744", 8, "eb", "1800008bf883f8ffeb2a4489642428c744", 8, ""),
            }),
            new TargetFile("HFEngine.dll", "HfEng64Pch", 689992, "b352dca8a72d8e5f3c4253758afa0ec6", "16.2026.12.64", new PatchPoint[] {
                new PatchPoint(0, 0x10530, "cccccccccccccccc48895c24084889742410574883ec3033", 8, "c3", "ccccccccccccccccc3895c24084889742410574883ec3033", 8, "HotFolder 页数限制：跳过 HFEngine 的页数许可检查，避免触发 ERR_HF_LIMIT_STOPPED"),
                new PatchPoint(1, 0x28406, "488b11ff52208bf83bd80f4cfb8bc68945b78975bb488975", 8, "bfffffff7f", "488b11ff52208bf8bfffffff7f8bc68945b78975bb488975", 8, "HotFolder 导出页数限制：导出函数强制 allowedPages=0x7fffffff，跳过 min 截断与 only the first N pages were saved 警告"),
                new PatchPoint(2, 0x285ef, "4e10488b01ff50103dffffff7f0f848600000049837e1000", 8, "e986000000", "4e10488b01ff5010e9860000000f848600000049837e1000", 8, "HotFolder 导出页数限制：跳过导出后配额扣减回写，保持限制对象原值"),
            }),
        };

        public static int TotalPoints
        {
            get
            {
                int n = 0;
                foreach (TargetFile f in Files) n += f.Points.Length;
                return n;
            }
        }

        private static int FindBytes(byte[] data, byte[] pat, int start)
        {
            int n = data.Length, m = pat.Length;
            if (m == 0 || n < m) return -1;
            byte b0 = pat[0];
            int last = n - m;
            for (int i = start; i <= last; i++)
            {
                if (data[i] != b0) continue;
                int j = 1;
                while (j < m && data[i + j] == pat[j]) j++;
                if (j == m) return i;
            }
            return -1;
        }

        public static string Md5Hex(byte[] data)
        {
            using (MD5 md5 = MD5.Create())
            {
                byte[] h = md5.ComputeHash(data);
                StringBuilder sb = new StringBuilder();
                for (int i = 0; i < h.Length; i++) sb.Append(h[i].ToString("x2"));
                return sb.ToString();
            }
        }

        public static string FindDefaultDir()
        {
            string[] roots = new string[] {
                @"SOFTWARE\Microsoft\Windows\CurrentVersion\Uninstall",
                @"SOFTWARE\WOW6432Node\Microsoft\Windows\CurrentVersion\Uninstall"
            };
            foreach (string root in roots)
            {
                try
                {
                    using (RegistryKey rk = Registry.LocalMachine.OpenSubKey(root))
                    {
                        if (rk == null) continue;
                        foreach (string sub in rk.GetSubKeyNames())
                        {
                            try
                            {
                                using (RegistryKey k = rk.OpenSubKey(sub))
                                {
                                    if (k == null) continue;
                                    string dn = k.GetValue("DisplayName") as string;
                                    if (dn == null || dn.IndexOf("ABBYY FineReader", StringComparison.OrdinalIgnoreCase) < 0) continue;
                                    string loc = k.GetValue("InstallLocation") as string;
                                    if (!string.IsNullOrEmpty(loc) && File.Exists(Path.Combine(loc.Trim('"'), "FineReader.exe"))) return loc.Trim('"');
                                }
                            }
                            catch { }
                        }
                    }
                }
                catch { }
            }
            string[] guesses = new string[] {
                Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.ProgramFiles), @"ABBYY FineReader PDF 16"),
                Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.ProgramFilesX86), @"ABBYY FineReader PDF 16")
            };
            foreach (string g in guesses) if (File.Exists(Path.Combine(g, "FineReader.exe"))) return g;
            return "";
        }

        // returns patched bytes if ok, null if fail
        public static byte[] CheckFile(TargetFile tf, string path, bool forceRescan, Logger log)
        {
            if (!File.Exists(path))
            {
                log.Line("  [失败] 文件不存在: " + path);
                return null;
            }
            byte[] data;
            try { data = File.ReadAllBytes(path); }
            catch (Exception ex)
            {
                log.Line("  [失败] 无法读取: " + ex.Message);
                return null;
            }
            string actualMd5 = Md5Hex(data);
            bool md5ok = string.Equals(actualMd5, tf.Md5, StringComparison.OrdinalIgnoreCase);
            if (!md5ok)
            {
                log.Line("  MD5 不匹配: 实际 " + actualMd5);
                log.Line("              期望 " + tf.Md5 + " (v" + tf.Version + ", " + tf.Size + " 字节)");
                if (!forceRescan)
                {
                    log.Line("  [失败] 版本/MD5 不匹配（如需按特征强制定位，请勾选“强制特征定位”或加 --force-rescan）。");
                    return null;
                }
                log.Line("  注意: 版本不同，按特征点继续扫描。");
            }
            byte[] outData = (byte[])data.Clone();
            bool ok = true;
            List<int[]> spans = new List<int[]>();
            int hit = 0;
            foreach (PatchPoint p in tf.Points)
            {
                int first = FindBytes(data, p.Pattern, 0);
                if (first < 0)
                {
                    log.Line("  [失败] #" + p.Index + " 特征未命中 (RVA 0x" + p.Rva.ToString("x") + ")");
                    ok = false; continue;
                }
                if (FindBytes(data, p.Pattern, first + 1) >= 0)
                {
                    log.Line("  [失败] #" + p.Index + " 特征命中不唯一 (RVA 0x" + p.Rva.ToString("x") + ")");
                    ok = false; continue;
                }
                bool bytesOk = true;
                for (int i = 0; i < p.Replacement.Length; i++)
                {
                    if (data[first + p.Offset + i] != p.Pattern[p.Offset + i]) { bytesOk = false; break; }
                }
                if (!bytesOk)
                {
                    log.Line("  [失败] #" + p.Index + " 目标字节与预期不符");
                    ok = false; continue;
                }
                int s = first + p.Offset, e = s + p.Replacement.Length;
                bool overlap = false;
                foreach (int[] sp in spans)
                {
                    if (!(e <= sp[0] || s >= sp[1])) { overlap = true; break; }
                }
                if (overlap)
                {
                    log.Line("  [失败] #" + p.Index + " 与其它补丁点重叠");
                    ok = false; continue;
                }
                spans.Add(new int[] { s, e });
                for (int i = 0; i < p.Replacement.Length; i++) outData[s + i] = p.Replacement[i];
                // post-patch verification window
                if (p.Verify.Length > 0)
                {
                    int vs = first + p.Offset - p.VerifyOffset;
                    bool vok = vs >= 0 && vs + p.Verify.Length <= outData.Length;
                    if (vok)
                    {
                        for (int i = 0; i < p.Verify.Length; i++)
                        {
                            if (outData[vs + i] != p.Verify[i]) { vok = false; break; }
                        }
                    }
                    if (!vok)
                    {
                        log.Line("  [失败] #" + p.Index + " 补偿后校验不匹配");
                        ok = false; continue;
                    }
                }
                hit++;
            }
            if (!ok)
            {
                log.Line("  中止: 特征定位未能唯一确定全部补丁点（" + hit + "/" + tf.Points.Length + "），拒绝写入。");
                return null;
            }
            log.Line("  校验通过: " + tf.Points.Length + " 个补丁点全部匹配（未写入）。");
            return outData;
        }

        public static bool CheckAll(string dir, bool forceRescan, Logger log, out Dictionary<string, byte[]> patched)
        {
            patched = new Dictionary<string, byte[]>();
            int pass = 0, fail = 0;
            foreach (TargetFile tf in Files)
            {
                log.Line("== " + tf.Name);
                byte[] b = CheckFile(tf, Path.Combine(dir, tf.Name), forceRescan, log);
                if (b != null) { patched[tf.Name] = b; pass++; }
                else fail++;
            }
            log.Line("");
            log.Line("完成: " + pass + " 个文件通过，" + fail + " 个文件未通过。");
            return fail == 0;
        }

        public static bool DoCheck(string dir, bool forceRescan, Logger log)
        {
            Dictionary<string, byte[]> d;
            return CheckAll(dir, forceRescan, log, out d);
        }

        public static bool DoPatch(string dir, bool forceRescan, Logger log)
        {
            Dictionary<string, byte[]> patched;
            bool ok = CheckAll(dir, forceRescan, log, out patched);
            if (!ok)
            {
                log.Line("未写入任何文件。");
                return false;
            }
            int written = 0;
            foreach (TargetFile tf in Files)
            {
                string path = Path.Combine(dir, tf.Name);
                string bak = path + ".fr16bak";
                try
                {
                    if (!File.Exists(bak)) File.Copy(path, bak, false);
                    File.WriteAllBytes(path, patched[tf.Name]);
                    written++;
                    log.Line("已写入: " + tf.Name + "（备份: " + Path.GetFileName(bak) + "）");
                }
                catch (Exception ex)
                {
                    log.Line("写入失败: " + tf.Name + " : " + ex.Message);
                    return false;
                }
            }
            log.Line("");
            log.Line("完成: 已修补 " + written + "/" + Files.Length + " 个文件。");
            return written == Files.Length;
        }

        public static bool DoRestore(string dir, Logger log)
        {
            int n = 0;
            foreach (TargetFile tf in Files)
            {
                string path = Path.Combine(dir, tf.Name);
                string bak = path + ".fr16bak";
                if (!File.Exists(bak)) { log.Line("无备份: " + tf.Name); continue; }
                try
                {
                    File.Copy(bak, path, true);
                    n++;
                    log.Line("已还原: " + tf.Name);
                }
                catch (Exception ex)
                {
                    log.Line("还原失败: " + tf.Name + " : " + ex.Message);
                    return false;
                }
            }
            log.Line("");
            log.Line("完成: 已还原 " + n + "/" + Files.Length + " 个文件。");
            return n > 0;
        }
    }

    public class MainForm : Form
    {
        private TextBox txtDir;
        private TextBox txtLog;
        private CheckBox chkForce;
        private Button btnCheck, btnPatch, btnRestore, btnAbout, btnExit, btnBrowse;
        private bool busy = false;

        public MainForm(string initialDir)
        {
            Text = "ABBYY FineReader 16 补丁工具  ·  16.2026.12.64 v2";
            Font = new Font("Microsoft YaHei UI", 9F, FontStyle.Regular, GraphicsUnit.Point);
            AutoScaleMode = AutoScaleMode.None;
            ClientSize = new Size(680, 480);
            MinimumSize = new Size(600, 400);
            StartPosition = FormStartPosition.CenterScreen;
            AllowDrop = false;

            TableLayoutPanel root = new TableLayoutPanel();
            root.Dock = DockStyle.Fill;
            root.Padding = new Padding(12);
            root.ColumnCount = 1;
            root.ColumnStyles.Add(new ColumnStyle(SizeType.Percent, 100F));
            root.RowCount = 6;
            root.RowStyles.Add(new RowStyle(SizeType.AutoSize));
            root.RowStyles.Add(new RowStyle(SizeType.AutoSize));
            root.RowStyles.Add(new RowStyle(SizeType.AutoSize));
            root.RowStyles.Add(new RowStyle(SizeType.AutoSize));
            root.RowStyles.Add(new RowStyle(SizeType.AutoSize));
            root.RowStyles.Add(new RowStyle(SizeType.Percent, 100F));
            Controls.Add(root);

            Label title = new Label();
            title.Text = "ABBYY FineReader 16 补丁工具  ·  16.2026.12.64 v2";
            title.Font = new Font("Microsoft YaHei UI", 11F, FontStyle.Bold, GraphicsUnit.Point);
            title.AutoSize = true;
            title.Margin = new Padding(0, 0, 0, 2);
            root.Controls.Add(title, 0, 0);

            Label subtitle = new Label();
            subtitle.Text = "目标版本 16.2026.12.64  ·  " + Patcher.Files.Length + " 个文件 / " + Patcher.TotalPoints + " 个补丁点  ·  支持备份与还原";
            subtitle.Font = new Font("Microsoft YaHei UI", 9F, FontStyle.Regular, GraphicsUnit.Point);
            subtitle.ForeColor = Color.DimGray;
            subtitle.AutoSize = true;
            subtitle.Margin = new Padding(0, 0, 0, 8);
            root.Controls.Add(subtitle, 0, 1);

            TableLayoutPanel dirRow = new TableLayoutPanel();
            dirRow.Dock = DockStyle.Fill;
            dirRow.AutoSize = true;
            dirRow.ColumnCount = 3;
            dirRow.ColumnStyles.Add(new ColumnStyle(SizeType.AutoSize));
            dirRow.ColumnStyles.Add(new ColumnStyle(SizeType.Percent, 100F));
            dirRow.ColumnStyles.Add(new ColumnStyle(SizeType.AutoSize));
            dirRow.Margin = new Padding(0, 0, 0, 4);
            Label lblDir = new Label();
            lblDir.Text = "安装目录";
            lblDir.AutoSize = true;
            lblDir.Anchor = AnchorStyles.Left;
            lblDir.Margin = new Padding(0, 4, 8, 4);
            txtDir = new TextBox();
            txtDir.Dock = DockStyle.Fill;
            txtDir.Margin = new Padding(0, 2, 8, 2);
            btnBrowse = new Button();
            btnBrowse.Text = "浏览...";
            btnBrowse.AutoSize = true;
            btnBrowse.MinimumSize = new Size(82, 28);
            btnBrowse.Margin = new Padding(0);
            btnBrowse.Click += delegate { BrowseDir(); };
            dirRow.Controls.Add(lblDir, 0, 0);
            dirRow.Controls.Add(txtDir, 1, 0);
            dirRow.Controls.Add(btnBrowse, 2, 0);
            root.Controls.Add(dirRow, 0, 2);

            chkForce = new CheckBox();
            chkForce.Text = "强制特征定位（跳过 MD5 / 版本校验，适用于其它小版本）";
            chkForce.AutoSize = true;
            chkForce.Margin = new Padding(0, 4, 0, 6);
            root.Controls.Add(chkForce, 0, 3);

            FlowLayoutPanel buttons = new FlowLayoutPanel();
            buttons.Dock = DockStyle.Fill;
            buttons.AutoSize = true;
            buttons.WrapContents = true;
            buttons.Margin = new Padding(0, 0, 0, 8);
            btnCheck = MakeBtn("检查");
            btnPatch = MakeBtn("打补丁");
            btnRestore = MakeBtn("还原");
            btnAbout = MakeBtn("关于");
            btnExit = MakeBtn("退出");
            btnCheck.Click += delegate { RunCheck(); };
            btnPatch.Click += delegate { RunPatch(); };
            btnRestore.Click += delegate { RunRestore(); };
            btnAbout.Click += delegate { ShowAbout(); };
            btnExit.Click += delegate { Close(); };
            buttons.Controls.Add(btnCheck);
            buttons.Controls.Add(btnPatch);
            buttons.Controls.Add(btnRestore);
            buttons.Controls.Add(btnAbout);
            buttons.Controls.Add(btnExit);
            root.Controls.Add(buttons, 0, 4);

            txtLog = new TextBox();
            txtLog.Dock = DockStyle.Fill;
            txtLog.Multiline = true;
            txtLog.ReadOnly = true;
            txtLog.ScrollBars = ScrollBars.Vertical;
            txtLog.WordWrap = true;
            txtLog.Font = new Font("Microsoft YaHei UI", 9F, FontStyle.Regular, GraphicsUnit.Point);
            txtLog.BackColor = Color.White;
            txtLog.Margin = new Padding(0);
            root.Controls.Add(txtLog, 0, 5);

            AcceptButton = btnCheck;
            CancelButton = btnExit;

            txtDir.Text = string.IsNullOrEmpty(initialDir) ? Patcher.FindDefaultDir() : initialDir;
            AppendLog("请选择 ABBYY FineReader PDF 16 的安装目录（包含 FineReader.exe 的目录），然后点击“检查”或“打补丁”。\r\n");
            AppendLog("检查为只读；“打补丁”会先把原文件备份为 *.fr16bak，再写入。\r\n\r\n");
        }

        private Button MakeBtn(string text)
        {
            Button b = new Button();
            b.Text = text;
            b.AutoSize = true;
            b.MinimumSize = new Size(78, 30);
            b.Margin = new Padding(0, 0, 8, 0);
            return b;
        }

        private void AppendLog(string s)
        {
            txtLog.AppendText(s);
            txtLog.SelectionStart = txtLog.TextLength;
            txtLog.ScrollToCaret();
        }

        private void SetBusy(bool b)
        {
            busy = b;
            btnBrowse.Enabled = !b;
            btnCheck.Enabled = !b;
            btnPatch.Enabled = !b;
            btnRestore.Enabled = !b;
            btnAbout.Enabled = !b;
            btnCheck.UseWaitCursor = b;
        }

        private string GetDir()
        {
            string d = txtDir.Text.Trim().Trim('"');
            if (string.IsNullOrEmpty(d)) { MessageBox.Show(this, "请先选择安装目录。", "提示", MessageBoxButtons.OK, MessageBoxIcon.Information); return null; }
            if (!Directory.Exists(d)) { MessageBox.Show(this, "目录不存在:\r\n" + d, "提示", MessageBoxButtons.OK, MessageBoxIcon.Warning); return null; }
            return d;
        }

        private void BrowseDir()
        {
            using (FolderBrowserDialog dlg = new FolderBrowserDialog())
            {
                dlg.Description = "选择 ABBYY FineReader PDF 16 安装目录";
                string cur = txtDir.Text.Trim();
                if (Directory.Exists(cur)) dlg.SelectedPath = cur;
                if (dlg.ShowDialog(this) == DialogResult.OK) txtDir.Text = dlg.SelectedPath;
            }
        }

        private void RunCheck()
        {
            if (busy) return;
            string dir = GetDir(); if (dir == null) return;
            if (!Regex.IsMatch(dir, ".")) return;
            SetBusy(true); txtLog.Text = "";
            try
            {
                Logger log = new Logger(txtLog, false);
                log.Line("目标目录: " + dir);
                log.Line("模式: 仅校验" + (chkForce.Checked ? "（强制特征定位）" : ""));
                log.Line("");
                bool ok = Patcher.DoCheck(dir, chkForce.Checked, log);
                if (ok) MessageBox.Show(this, "检查通过：" + Patcher.Files.Length + " 个文件、" + Patcher.TotalPoints + " 个补丁点全部匹配（未写入）。", "检查完成", MessageBoxButtons.OK, MessageBoxIcon.Information);
                else MessageBox.Show(this, "检查未通过，详见日志。", "检查结果", MessageBoxButtons.OK, MessageBoxIcon.Warning);
            }
            catch (Exception ex) { AppendLog("\r\n异常: " + ex.Message + "\r\n"); }
            finally { SetBusy(false); }
        }

        private void RunPatch()
        {
            if (busy) return;
            string dir = GetDir(); if (dir == null) return;
            if (MessageBox.Show(this, "将检查并修改目录中的 " + Patcher.Files.Length + " 个目标文件。\r\n首次写入前会生成 *.fr16bak 备份，是否继续？", "确认打补丁", MessageBoxButtons.OKCancel, MessageBoxIcon.Question) != DialogResult.OK) return;
            SetBusy(true); txtLog.Text = "";
            try
            {
                Logger log = new Logger(txtLog, false);
                log.Line("目标目录: " + dir);
                log.Line("模式: 打补丁" + (chkForce.Checked ? "（强制特征定位）" : ""));
                log.Line("");
                bool ok = Patcher.DoPatch(dir, chkForce.Checked, log);
                if (ok) MessageBox.Show(this, "补丁已写入。如 FineReader 正在运行，请重启后再查看许可状态。", "完成", MessageBoxButtons.OK, MessageBoxIcon.Information);
                else MessageBox.Show(this, "操作未完成，详见日志。", "结果", MessageBoxButtons.OK, MessageBoxIcon.Warning);
            }
            catch (Exception ex) { AppendLog("\r\n异常: " + ex.Message + "\r\n"); }
            finally { SetBusy(false); }
        }

        private void RunRestore()
        {
            if (busy) return;
            string dir = GetDir(); if (dir == null) return;
            if (MessageBox.Show(this, "将从 *.fr16bak 备份还原 " + Patcher.Files.Length + " 个目标文件，是否继续？", "确认还原", MessageBoxButtons.OKCancel, MessageBoxIcon.Question) != DialogResult.OK) return;
            SetBusy(true); txtLog.Text = "";
            try
            {
                Logger log = new Logger(txtLog, false);
                log.Line("目标目录: " + dir);
                log.Line("模式: 还原");
                log.Line("");
                bool ok = Patcher.DoRestore(dir, log);
                if (ok) MessageBox.Show(this, "还原完成。", "完成", MessageBoxButtons.OK, MessageBoxIcon.Information);
                else MessageBox.Show(this, "没有可还原的备份，或还原失败，详见日志。", "结果", MessageBoxButtons.OK, MessageBoxIcon.Warning);
            }
            catch (Exception ex) { AppendLog("\r\n异常: " + ex.Message + "\r\n"); }
            finally { SetBusy(false); }
        }

        private void ShowAbout()
        {
            string s = "ABBYY FineReader 16 补丁工具  " + Patcher.ToolVersion + "\r\n\r\n" +
                       "支持目标: ABBYY FineReader PDF 16.2026.12.64\r\n" +
                       "补丁点: " + Patcher.Files.Length + " 个文件 / " + Patcher.TotalPoints + " 个点\r\n" +
                       "命令行: --cli --dir <目录> --check | --patch | --restore [--force-rescan] [--log <文件>]\r\n\r\n" +
                       "首次打补丁会自动备份为 *.fr16bak；还原时从备份恢复。";
            MessageBox.Show(this, s, "关于", MessageBoxButtons.OK, MessageBoxIcon.Information);
        }
    }

    public static class Program
    {
        [STAThread]
        public static int Main(string[] args)
        {
            bool cli = false, check = false, patch = false, restore = false, force = false, help = false;
            string dir = null, logPath = null;
            for (int i = 0; i < args.Length; i++)
            {
                string a = args[i].ToLowerInvariant();
                if (a == "--cli") cli = true;
                else if (a == "--check") check = true;
                else if (a == "--patch") patch = true;
                else if (a == "--restore") restore = true;
                else if (a == "--force-rescan" || a == "--no-checksum") force = true;
                else if (a == "--keep-signature") { }
                else if (a == "--help" || a == "-h" || a == "/?") help = true;
                else if (a == "--dir" && i + 1 < args.Length) dir = args[++i];
                else if (a == "--log" && i + 1 < args.Length) logPath = args[++i];
                else if (!a.StartsWith("--") && dir == null) dir = args[i];
            }
            if (help)
            {
                string h = "FineReaderPatch 16.2026.12.64\r\n用法: FineReaderPatch.exe [--cli --dir <安装目录> --check|--patch|--restore [--force-rescan] [--log <文件>]]\r\n不加 --cli 启动图形界面。\r\n";
                try { Console.Out.Write(h); } catch { }
                return 0;
            }
            if (!cli && args.Length == 0)
            {
                Application.EnableVisualStyles();
                Application.SetCompatibleTextRenderingDefault(false);
                Application.Run(new MainForm(null));
                return 0;
            }
            if (!cli)
            {
                Application.EnableVisualStyles();
                Application.SetCompatibleTextRenderingDefault(false);
                Application.Run(new MainForm(dir));
                return 0;
            }
            // CLI mode
            Logger log = new Logger(null, true);
            if (string.IsNullOrEmpty(dir)) dir = Patcher.FindDefaultDir();
            if (string.IsNullOrEmpty(dir) || !Directory.Exists(dir))
            {
                log.Line("错误: 未指定有效目录 (--dir)。");
                if (logPath != null) try { File.WriteAllText(logPath, log.Text, new UTF8Encoding(true)); } catch { }
                return 1;
            }
            log.Line("ABBYY FineReader 16 补丁工具 " + Patcher.ToolVersion);
            log.Line("目标目录: " + dir);
            log.Line("模式: " + (restore ? "还原" : (check ? "仅校验" : "打补丁")) + (force ? "（强制特征定位）" : ""));
            log.Line("");
            bool ok;
            if (restore) ok = Patcher.DoRestore(dir, log);
            else if (check) ok = Patcher.DoCheck(dir, force, log);
            else ok = Patcher.DoPatch(dir, force, log);
            if (logPath != null) { try { File.WriteAllText(logPath, log.Text, new UTF8Encoding(true)); } catch { } }
            return ok ? 0 : 1;
        }
    }
}
