"""Summarize saved FocusLink bench logs locally. No serial, HTTP or uploads."""
import argparse
from pathlib import Path
import re

MOTION = re.compile(r"(?:^|\s)(?:M,|motion=)([01?])(?=\s|$)")
REQUIRED = ("t", "wifi", "samples", "errors", "missed", "maxDt")
EXTRA = ("lastErr", "leads", "clipped")
UINT32_MAX = (1 << 32) - 1


def motion_counts(lines):
    """Count explicit reports only. Never infer stillness from missing lines."""
    counts = {"0": 0, "1": 0, "?": 0}
    for line in lines:
        match = MOTION.search(line)
        if match:
            counts[match[1]] += 1
        elif re.search(r"(?:^|\s)(?:M,|motion=)", line):
            raise ValueError("活动记录格式不完整，请检查 M,0、M,1 或 M,?")
    if not sum(counts.values()):
        raise ValueError("找不到 MotionCheck 或 SensorCheck 的活动记录")
    return counts


def ecg_summary(lines, wifi):
    """Use the first and last complete records in one capture, never across boots."""
    first = prev = None
    elapsed = 0
    for line in lines:
        if "FocusLink wristband booting..." in line and prev is not None:
            raise ValueError("出现重启，请按启动轮次拆分日志")
        if "[ECG]" not in line:
            continue
        row = {}
        for item in line.split("[ECG]", 1)[1].split():
            key, _, value = item.partition("=")
            if key not in REQUIRED + EXTRA:
                continue
            if key in row or not re.fullmatch(r"-?[0-9]{1,10}", value):
                raise ValueError("心电记录字段格式错误")
            row[key] = int(value)
            if key == "lastErr":
                if not -(1 << 31) <= row[key] < 1 << 31:
                    raise ValueError("错误码超出范围")
            elif not 0 <= row[key] <= UINT32_MAX:
                raise ValueError("心电计数超出范围")
        if not all(k in row for k in REQUIRED) or sum(k in row for k in EXTRA) not in (0, 3):
            raise ValueError("心电记录缺字段，请使用完整的 [ECG] 行")
        if row["wifi"] != wifi:
            raise ValueError("日志中的 wifi 开关与所选工况不一致")
        if first is None:
            first = row
        else:
            if row.keys() != first.keys():
                raise ValueError("不能混用新旧日志格式")
            dt = (row["t"] - prev["t"]) & UINT32_MAX
            if not 0 < dt <= 120000 or any(row[k] < prev[k] for k in row
                                         if k not in ("t", "wifi", "lastErr")):
                raise ValueError("时间或计数异常，请检查是否重启、重复或跨段")
            if "leads" in row and (row["leads"] - prev["leads"] +
                                    row["clipped"] - prev["clipped"] >
                                    row["samples"] - prev["samples"]):
                raise ValueError("脱落与削顶增量超过成功采样总数")
            elapsed += dt
        prev = row
    if not elapsed:
        raise ValueError("需要同一次启动中至少两行 [ECG] 记录")
    return {
        "elapsed": elapsed, "maxDt": prev["maxDt"],
        "lastErr": prev.get("lastErr") if prev["errors"] > first["errors"] else None,
        **{k: prev[k] - first[k] if k in first else None
           for k in ("samples", "errors", "missed", "leads", "clipped")},
    }


def read_log(path):
    # Arduino IDE text export or Windows PowerShell Out-File. Ignore unrelated
    # lines (e.g. boot banners and credentials) and never echo them on errors.
    data = path.read_bytes()
    encoding = "utf-16" if data.startswith((b"\xff\xfe", b"\xfe\xff")) else "utf-8-sig"
    return data.decode(encoding, errors="replace").splitlines()


def report(args):
    out = ["# FocusLink 采样日志汇总", "",
           "仅统计本地输入日志。工况由操作者标记，程序无法核实信号来源或网页流量。", ""]
    if args.still or args.moving:
        out.extend(["## 腕部活动", "",
                    "| 工况 | 静止 | 活动 | 未知 | 行数 | 目标 30 行 |",
                    "| --- | ---: | ---: | ---: | ---: | --- |"])
        for label, path in (("静置", args.still), ("活动", args.moving)):
            if path:
                c = motion_counts(read_log(path))
                n = sum(c.values())
                flag = "已收齐" if n == 30 else "请核对时长"
                out.append(f"| {label} | {c['0']} | {c['1']} | {c['?']} | {n} | {flag} |")
        out.extend(["", "仅计实际输出的行，缺行无法推断。腕部动作不能证明起身或走动。", ""])
    if args.wifi_off or args.wifi_on or args.web:
        out.extend(["## 心电台架", "",
                    "| 工况 | 秒 | 成功读取 | 读取/秒 | 错误 | 漏采估计 | 脱落 | 削顶 | 最大间隔 ms | 最近错误码 |",
                    "| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |"])
        for label, path, wifi in (("关热点", args.wifi_off, 0),
                                  ("开热点", args.wifi_on, 1), ("网页轮询", args.web, 1)):
            if path:
                d = ecg_summary(read_log(path), wifi)
                sec = d["elapsed"] / 1000
                if not 59 <= sec <= 61:
                    label += "（偏离 60 秒）"
                fields = [label, f"{sec:.3f}", d["samples"], f"{d['samples'] / sec:.2f}",
                          d["errors"], d["missed"], d["leads"], d["clipped"],
                          d["maxDt"], d["lastErr"]]
                out.append("| " + " | ".join("—" if x is None else str(x) for x in fields) + " |")
        out.extend(["", "除开机以来的最大间隔，计数均为首尾差。成功读取包含脱落与削顶，不能据此确定心搏有效。",
                    "横线表示旧日志没有该项或本段未新增错误。热点开关来自固件配置，未核实无线连接。", ""])
    return "\n".join(out)


def main():
    cli = argparse.ArgumentParser(description=__doc__)
    for name in ("still", "moving", "wifi-off", "wifi-on", "web"):
        cli.add_argument("--" + name, type=Path, metavar="LOG")
    cli.add_argument("--output", type=Path, metavar="NEW.md")
    args = cli.parse_args()
    if not any((args.still, args.moving, args.wifi_off, args.wifi_on, args.web)):
        cli.error("至少指定一份输入日志")
    try:
        result = report(args)
        if args.output:
            with args.output.open("x", encoding="utf-8", newline="\n") as file:
                file.write(result)
        else:
            print(result)
    except FileExistsError:
        cli.error("输出文件已存在，请换一个新文件名")
    except OSError:
        cli.error("无法读写文件，请检查路径和权限")
    except ValueError as error:
        cli.error(str(error))


if __name__ == "__main__":
    main()
