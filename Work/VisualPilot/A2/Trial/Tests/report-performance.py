"""Summarise a complete UE -OceanStills run against the v1.4 camera list."""
from collections import defaultdict
from math import ceil, isfinite
from pathlib import Path
from statistics import median
import argparse


def samples(log, views):
    names = [s.split()[0] for s in views.read_text().splitlines() if s.strip()]
    expected = [(name, index) for name in names for index in range(13, 53)]
    results = defaultdict(list)
    count = 0
    with log.open(encoding='utf-8-sig', errors='replace') as stream:
        for line in stream:
            if 'OceanProfile ' not in line:
                continue
            name, frame, cpu, water, dt = line.split('OceanProfile ')[-1].split()
            if count >= len(expected) or (name, int(frame)) != expected[count]:
                raise ValueError(f'{log} unexpected sample {name} {frame} at offset {count}')
            row = tuple(map(float, (cpu, water, dt)))
            if not all(isfinite(x) and x >= 0 for x in row):
                raise ValueError(f'{log} invalid timings {row}')
            results[name].append(row)
            count += 1
    if count != len(expected):
        raise ValueError(f'{log} only {count}/{len(expected)} samples')
    return results


def report(log, views):
    print(log.name, '  n   CPU50  CPUmax  sea50  frame50  frame95  frames>50ms')
    for name, series in samples(log, views).items():
        cpu, water, dt = zip(*series)
        p95 = sorted(dt)[ceil(.95 * len(dt)) - 1]
        print(f'{name:12} {len(dt):3} {median(cpu):6.2f} {max(cpu):7.2f} '
              f'{median(water):6.2f} {median(dt):8.2f} {p95:8.2f} {sum(t>50 for t in dt):6}')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('log', type=Path, nargs='+')
    parser.add_argument('--views', type=Path, default=Path(__file__).with_name('PerfViews14.txt'))
    args = parser.parse_args()
    for path in args.log:
        report(path, args.views)
