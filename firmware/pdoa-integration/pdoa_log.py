#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""PDoA 跟随套件串口抓包/标定工具（PC 端，第 2 周台架用）

用法：
  python pdoa_log.py --port COM5                       # 自动识别 ASCII/二进制
  python pdoa_log.py --port COM5 --mode ascii --baud 115200
  python pdoa_log.py --port COM5 --mode bin  --baud 921600
  python pdoa_log.py --sim                             # 无硬件，造数据演示
  python pdoa_log.py --port COM5 --csv calib.csv       # 存 CSV 做标定

说明：
  1) 套件协议以厂家文档为准；本工具对两类最常见输出做了兼容：
     - ASCII：一行两个数，如 "1.234,-4.5" / "D:1.234 A:-4.5" / "1234,-45"
       （第一个是距离 m 或 mm，第二个是角度 deg 或 0.1deg，用 --scale 指定）
     - 二进制：0x55 0xAA | len | int16 dist | int16 angle | checksum
  2) 抓 30 s 就能看出：帧率、角度符号、0° 朝向、量程与跳变。
"""
import argparse
import csv
import math
import random
import re
import sys
import time

try:
    import serial
except ImportError:
    serial = None

NUM = re.compile(r"-?\d+\.?\d*")


def parse_ascii(line, dist_scale, ang_scale):
    nums = NUM.findall(line)
    if len(nums) < 2:
        return None
    try:
        d = float(nums[0]) * dist_scale
        a = float(nums[1]) * ang_scale
    except ValueError:
        return None
    return d, a


class BinParser:
    """0x55 0xAA | len | payload | sum，payload = int16 dist_mm, int16 ang_0.1deg"""

    def __init__(self):
        self.buf = bytearray()

    def feed(self, chunk):
        out = []
        self.buf.extend(chunk)
        while True:
            i = self.buf.find(b"\x55\xaa")
            if i < 0:
                self.buf.clear()
                break
            if i:
                del self.buf[:i]
            if len(self.buf) < 3:
                break
            n = self.buf[2]
            total = 3 + n + 1
            if len(self.buf) < total:
                break
            payload = self.buf[3:3 + n]
            chk = self.buf[3 + n]
            if sum(self.buf[:3 + n]) & 0xFF == chk and n >= 4:
                d = int.from_bytes(payload[0:2], "little", signed=True) / 1000.0
                a = int.from_bytes(payload[2:4], "little", signed=True) / 10.0
                out.append((d, a))
            del self.buf[:total]
        return out


def fmt(v):
    return "----" if v is None else f"{v:+.3f}"


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--port", default=None)
    ap.add_argument("--baud", type=int, default=115200)
    ap.add_argument("--mode", choices=["auto", "ascii", "bin"], default="auto")
    ap.add_argument("--dist-scale", type=float, default=1.0,
                    help="ASCII 距离换算到米：输出 mm 则填 0.001")
    ap.add_argument("--ang-scale", type=float, default=1.0,
                    help="ASCII 角度换算到度：输出 0.1deg 则填 0.1")
    ap.add_argument("--csv", default=None)
    ap.add_argument("--sim", action="store_true")
    ap.add_argument("--secs", type=float, default=0, help="0=一直跑，Ctrl+C 结束")
    args = ap.parse_args()

    csvf = None
    writer = None
    if args.csv:
        csvf = open(args.csv, "w", newline="", encoding="utf-8-sig")
        writer = csv.writer(csvf)
        writer.writerow(["t", "dist_m", "angle_deg"])

    n = 0
    t0 = last_report = time.time()
    last_d = last_a = None
    dmin, dmax = 9e9, -9e9
    amin, amax = 9e9, -9e9

    def handle(d, a):
        nonlocal n, last_d, last_a, dmin, dmax, amin, amax
        n += 1
        last_d, last_a = d, a
        dmin, dmax = min(dmin, d), max(dmax, d)
        amin, amax = min(amin, a), max(amax, a)
        if writer:
            writer.writerow([f"{time.time() - t0:.3f}", f"{d:.3f}", f"{a:.3f}"])

    try:
        if args.sim:
            print("SIM 模式：合成 1.5–7 m 目标，Ctrl+C 结束")
            i = 0
            while True:
                i += 1
                d = 3.0 + 1.5 * math.sin(i / 20.0) + random.gauss(0, 0.02)
                a = 12 * math.sin(i / 9.0) + random.gauss(0, 0.3)
                handle(d, a)
                if time.time() - last_report > 0.5:
                    hz = n / (time.time() - t0)
                    print(f"  hz={hz:5.1f}  d={fmt(last_d)} m  a={fmt(last_a)}°  "
                          f"d[{dmin:.2f},{dmax:.2f}]  a[{amin:.1f},{amax:.1f}]")
                    last_report = time.time()
                if args.secs and time.time() - t0 > args.secs:
                    break
                time.sleep(0.02)
        if args.sim:
            return 0
        if not args.port:
            print("没有 --port，也没有 --sim。用 `--sim` 看效果，或接上串口。")
            return 1
        if serial is None:
            print("缺少 pyserial：pip install pyserial")
            return 1

        ser = serial.Serial(args.port, args.baud, timeout=0.05)
        mode = args.mode
        if mode == "auto":
            probe = ser.read(256)
            printable = sum(32 <= b < 127 or b in (10, 13) for b in probe)
            mode = "ascii" if probe and printable > len(probe) * 0.8 else "bin"
            print(f"自动识别：{mode}（探测 {len(probe)} 字节）")
        bp = BinParser()
        linebuf = b""

        print("开始采集，Ctrl+C 结束")
        while True:
            chunk = ser.read(256)
            if not chunk:
                time.sleep(0.001)
                continue
            if mode == "bin":
                for d, a in bp.feed(chunk):
                    handle(d, a)
            else:
                linebuf += chunk
                while b"\n" in linebuf:
                    line, linebuf = linebuf.split(b"\n", 1)
                    r = parse_ascii(line.decode("ascii", "ignore"), args.dist_scale, args.ang_scale)
                    if r:
                        handle(*r)
            if time.time() - last_report > 0.5:
                hz = n / (time.time() - t0)
                print(f"  hz={hz:5.1f}  d={fmt(last_d)} m  a={fmt(last_a)}°  "
                      f"d[{dmin:.2f},{dmax:.2f}]  a[{amin:.1f},{amax:.1f}]  帧={n}")
                last_report = time.time()
            if args.secs and time.time() - t0 > args.secs:
                break
    except KeyboardInterrupt:
        pass
    finally:
        if csvf:
            csvf.close()
            print(f"CSV 已存：{args.csv}")
        print(f"总计 {n} 帧，平均 {n / max(time.time() - t0, 1e-6):.1f} Hz")
    return 0


if __name__ == "__main__":
    sys.exit(main())