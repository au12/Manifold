"""Prints what the newest crash reports of the simulator say, short enough for a run's log: the cause and the calls that led there.

    python3 apps/ios/tools/print-crash.py
"""
import glob, json, os, sys

for path in sorted(glob.glob(os.path.expanduser('~/Library/Logs/DiagnosticReports/*.ips')), key=os.path.getmtime)[-4:]:
    try:
        r = json.loads(open(path, encoding='utf-8', errors='replace').read().split('\n', 1)[1])
    except (ValueError, IndexError):
        continue
    if 'Manifold' not in r.get('procName', ''): continue
    e = r.get('exception', {}); print(f"CRASH {os.path.basename(path)}: {e.get('type')} {e.get('signal')} {e.get('subtype', '')} {r.get('termination', {}).get('indicator', '')}")
    for lines in r.get('asi', {}).values():
        for line in lines: print('CRASH says:', line[:600])
    images = r.get('usedImages', []); at = r.get('faultingThread', 0); calls = [r.get('lastExceptionBacktrace', [])] + [r['threads'][at].get('frames', [])] if r.get('threads') else []
    for frames in calls:
        for k, f in enumerate(frames[:45]):
            i = f.get('imageIndex', -1); where = images[i].get('name', '?') if 0 <= i < len(images) else '?'
            print(f"CRASH {k:2} {where}: {f.get('symbol', hex(f.get('imageOffset', 0)))[:180]} {f.get('sourceFile', '')}:{f.get('sourceLine', '')}")
sys.stdout.flush()
