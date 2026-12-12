#!/usr/bin/env python3
"""実機で動いている Komono を、同じ LAN の PC から調べる。

実機側の準備: データのディレクトリ (Switch では sdmc:/switch/komono) の env.txt に
    KOMONO_DEBUG_PORT=8321
と書いて起動する。起動したときの通知にアドレスが出る。認証はないので、調べ終わったら消す。

使い方 (接続先は --host か環境変数 KOMONO_DEBUG_HOST で指定する):
    komono_debug.py --host 192.168.0.10 status
    komono_debug.py log -f               ログを追いかける
    komono_debug.py stats -w             統計を 1 秒ごとに出す
    komono_debug.py frames               映像を出す間隔の乱れを調べる
    komono_debug.py get avsync video-sync
    komono_debug.py set video-sync display-resample
    komono_debug.py display 120,60 --no-vrr
"""

import argparse
import collections
import csv
import io
import json
import os
import statistics
import sys
import time
import urllib.error
import urllib.parse
import urllib.request

DEFAULT_PORT = 8321


class Client:
    def __init__(self, host):
        self.base = "http://" + (host if ":" in host else f"{host}:{DEFAULT_PORT}")

    def request(self, method, path, **query):
        url = self.base + path
        if query:
            url += "?" + urllib.parse.urlencode(query)
        request = urllib.request.Request(url, method=method, headers={"X-Komono-Debug": "1"})
        try:
            with urllib.request.urlopen(request, timeout=10) as response:
                return response.read().decode("utf-8", "replace")
        except urllib.error.HTTPError as e:
            sys.exit(f"{e.code}: {e.read().decode('utf-8', 'replace').strip()}")
        except OSError as e:
            sys.exit(f"{self.base} に接続できません: {e}")


def show_log(client, follow):
    since = 0
    while True:
        text = client.request("GET", "/log", since=since)
        if text:
            print(text, end="", flush=True)
            since = int(text.splitlines()[-1].split(" ", 1)[0])
        if not follow:
            return
        time.sleep(1)


def show_stats(client, watch):
    while watch:
        s = json.loads(client.request("GET", "/stats"))
        cpu = "/".join(f"{u * 100:.0f}" for u in s["cpu_usage"])
        print(
            f"{time.strftime('%H:%M:%S')} {s['decoder']} {s['fps']:.2f}fps drawn {s['drawn_fps']:.1f} "
            f"ui {s['ui_fps']:.1f} late {s['late_frames']} drops {s['frame_drops']}/{s['decoder_drops']} "
            f"cache {s['cached_s']:.2f}s render {s['render_avg_ms']:.1f}/{s['render_max_ms']:.1f}ms "
            f"interval {s['present_interval']} cpu {cpu}",
            flush=True,
        )
        time.sleep(1)
    print(client.request("GET", "/stats"), end="")


def describe(name, values):
    values = sorted(values)
    p = lambda q: values[min(len(values) - 1, int(len(values) * q))]
    print(
        f"{name}: 平均 {statistics.mean(values):.2f} / 標準偏差 {statistics.pstdev(values):.2f} / "
        f"最小 {values[0]:.2f} / 中央 {p(0.5):.2f} / 99% {p(0.99):.2f} / 最大 {values[-1]:.2f} ms"
    )


def show_frames(client, output):
    text = client.request("GET", "/frames")
    if output:
        with open(output, "w", encoding="utf-8", newline="") as f:
            f.write(text)
    rows = list(csv.DictReader(io.StringIO(text)))
    times = [int(r["time_us"]) / 1000 for r in rows]
    shown = [i for i, r in enumerate(rows) if r["new"] == "1"]
    if len(shown) < 3:
        sys.exit("映像のフレームの記録が足りません")

    print(f"UI {len(rows)} フレーム、映像 {len(shown)} フレーム、{(times[-1] - times[0]) / 1000:.1f} 秒")
    describe("UI のフレームの間隔", [b - a for a, b in zip(times, times[1:])])
    describe("映像のフレームの間隔", [times[b] - times[a] for a, b in zip(shown, shown[1:])])
    describe("mpv の描画時間", [int(rows[i]["render_us"]) / 1000 for i in shown])
    late = [-int(rows[i]["target_offset_us"]) / 1000 for i in shown if rows[i]["target_offset_us"]]
    if late:
        describe("表示予定時刻からの遅れ", late)

    # 映像の 1 フレームを、UI の何フレームのあいだ出したか。1 つの値に揃っていれば滑らかに見える
    gaps = [b - a for a, b in zip(shown, shown[1:])]
    print("映像 1 フレームを出した長さ (UI のフレーム数: 回数):")
    for gap, count in sorted(collections.Counter(gaps).items()):
        print(f"  {gap:3}: {count:5} ({count * 100 / len(gaps):.1f}%)")
    print("最後の 60 フレーム分:", " ".join(map(str, gaps[-60:])))


def main():
    for stream in (sys.stdout, sys.stderr):
        stream.reconfigure(encoding="utf-8")

    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--host", default=os.environ.get("KOMONO_DEBUG_HOST"), help="実機のアドレス[:ポート]")
    commands = parser.add_subparsers(dest="command", required=True)
    commands.add_parser("status", help="アプリと画面の状態")
    log = commands.add_parser("log", help="ログ")
    log.add_argument("-f", "--follow", action="store_true")
    log.add_argument("--level", choices=["info", "debug"], help="ログの細かさを変える")
    stats = commands.add_parser("stats", help="再生の統計")
    stats.add_argument("-w", "--watch", action="store_true")
    frames = commands.add_parser("frames", help="直近 20 秒ほどの、フレームごとの記録")
    frames.add_argument("-o", "--output", help="元の CSV を保存する")
    get = commands.add_parser("get", help="mpv のプロパティを読む")
    get.add_argument("names", nargs="+")
    put = commands.add_parser("set", help="mpv のプロパティを変える")
    put.add_argument("name")
    put.add_argument("value")
    display = commands.add_parser("display", help="表示のフレームレートを変える (Switch 2)")
    display.add_argument("fps", help="120Hz のとき,60Hz のとき (例: 120,60)")
    display.add_argument("--no-vrr", action="store_true")
    args = parser.parse_args()
    if not args.host:
        parser.error("--host か KOMONO_DEBUG_HOST で接続先を指定してください")

    client = Client(args.host)
    if args.command == "status":
        print(client.request("GET", "/status"), end="")
    elif args.command == "log":
        if args.level:
            client.request("POST", "/log", level=args.level)
        show_log(client, args.follow)
    elif args.command == "stats":
        show_stats(client, args.watch)
    elif args.command == "frames":
        show_frames(client, args.output)
    elif args.command == "get":
        print(client.request("GET", "/mpv", names=",".join(args.names)), end="")
    elif args.command == "set":
        print(client.request("POST", "/mpv", name=args.name, value=args.value), end="")
    elif args.command == "display":
        print(client.request("POST", "/display", fps=args.fps, vrr=0 if args.no_vrr else 1), end="")


if __name__ == "__main__":
    try:
        main()
    except KeyboardInterrupt:
        pass
