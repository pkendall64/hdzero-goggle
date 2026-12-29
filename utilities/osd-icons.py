#!/usr/bin/env python3
"""Draw the icons of the goggle OSD (mkapp/app/resource/OSD/GOGGLE).

  osd-icons.py [output dir]

Needs ImageMagick 7. Each icon is drawn on a 56x56 grid and saved in 36x36 for
720p video and in 54x54 (FHD) for 1080p video. The goggles show the video where a
pixel is exactly VIDEO. There is no partial transparency, so the outer edge of an
icon is hard and black: a soft one would leave a gray fringe on the video.
"""
import pathlib
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor

ROOT = pathlib.Path(__file__).resolve().parent.parent
FONT = ROOT / 'utilities/font/Montserrat-Medium.ttf'
VIDEO, NEAR_VIDEO = '#7f7f7f', '#828282'
WHITE, RED, AMBER, OFF = '#F4F5F7', '#FF5A4F', '#FFC247', '#5C626B'
OVERSAMPLE = 8
TEXT_BOTTOM = 1

THERMOMETER = 'M27 3a5 5 0 0 1 5 5v11a8 8 0 1 1-10 0v-11a5 5 0 0 1 5-5z'
WAVES = ('M27 25.5a1.5 1.5 0 1 0 .01 0z', 'M19.5 19.5a10.6 10.6 0 0 1 15 0', 'M12 12a21.2 21.2 0 0 1 30 0')
FAN = 'M27 3a14 14 0 1 0 .01 0zM27 17c-7-5-4-11 1-11M27 17c8-2 12 4 8 9M27 17c-1 8-9 9-11 4'
LOCK = 'M19 15v-3a8 8 0 0 1 16 0v3M14 15h26v16h-26z'
SD_CARD = 'M17 4h14l7 7v20h-21zM12 5l30 26'
BATTERY = 'M9 7h31v22h-31zM40 13h5v10h-5'
BATTERY_LEVEL = 'M14 12h5v12h-5z'
RECORD = 'M27 6a11 11 0 1 0 .01 0z'


def path(d, fill='none', stroke='none', width=0, opacity=1):
    return (f"fill {fill} fill-opacity {opacity} stroke {stroke} stroke-width {width} "
            f"stroke-linejoin round stroke-linecap round path '{d}'")


def icon(color, lines='', solid='', off_lines='', off_solid='', text=''):
    """Lines and solid shapes, lit or off, all with a black edge."""
    draw = [path(d, stroke='black', width=8.5) for d in (off_lines, lines) if d]
    draw += [path(d, 'black', 'black', 5) for d in (off_solid, solid) if d]
    for c, d, s in ((OFF, off_lines, off_solid), (color, lines, solid)):
        if d:
            draw.append(path(d, stroke=c, width=3.5))
        if s:
            draw.append(path(s, c))
    return draw, text


def antenna(level):  # 0 to 5 bars
    # in pixels of the small icon, so that the edges are sharp in both sizes
    px = 56 / 36
    bars = [f'M{(4 + i * 6) * px - 1:.3f} {(32 - h) * px - 2:.3f}h{4 * px:.3f}v{h * px:.3f}h-{4 * px:.3f}z'
            for i, h in enumerate((6, 12, 16, 22, 28))]
    return icon(RED if level < 2 else WHITE, solid=''.join(bars[:level]), off_solid=''.join(bars[level:]))


def link_quality(level):  # 0 to 8
    lit = 1 + level // 3
    return icon((RED, AMBER, WHITE)[lit - 1], lines=''.join(WAVES[:lit]), off_lines=''.join(WAVES[lit:]),
                text=f'VLQ{level}')


def temperature(level, text):  # 1 to 8
    top = 20 - (level - 1) * 12 / 7
    return icon(WHITE if level < 5 else AMBER if level < 7 else RED, lines=THERMOMETER,
                solid=f'M25.5 {top:.1f}h3v{22 - top:.1f}a4 4 0 1 1-3 0z', text=text)


ICONS = {
    'llock.bmp': [icon(WHITE, lines=LOCK, text='3ms')],
    'noSdcard.bmp': [icon(AMBER, lines=SD_CARD, text='SD')],
    'recording.bmp': [icon(RED, solid=RECORD, text='REC')],
    # the warnings flash
    'lowBattery.gif': [icon(RED, lines=BATTERY, solid=BATTERY_LEVEL, text='LOW'), icon(WHITE, lines=BATTERY, text='LOW')],
    'VrxTemp7.gif': [temperature(8, 'VRX'), icon(WHITE, lines=THERMOMETER, text='VRX')],
}
ICONS.update({f'ant{i + 1}.bmp': [antenna(i)] for i in range(6)})
ICONS.update({f'VLQ{i + 1}.bmp': [link_quality(i)] for i in range(9)})
ICONS.update({f'VtxTemp{i}.bmp': [temperature(i, 'VTX')] for i in range(1, 9)})
ICONS.update({f'fan{i}.bmp': [icon(WHITE, lines=FAN, text=str(i))] for i in range(6)})


def save(name, frames, size, out):
    scale = size * OVERSAMPLE / 56
    args = ['magick', '+dither', '-delay', '50', '-dispose', 'none']
    for draw, text in frames:
        transform = f'scale {scale},{scale} translate 1,2 '
        args += ['(', '-size', f'{size * OVERSAMPLE}x{size * OVERSAMPLE}', 'xc:none']
        for step in draw:
            args += ['-draw', transform + step]
        if text:
            text_size = 17 if size >= 54 or len(text) > 3 else 19  # small letters need some help
            args += ['-font', str(FONT), '-pointsize', str(text_size), '-gravity', 'south']
            for style in ("fill black stroke black stroke-width 5 stroke-linejoin round", f'fill {WHITE} stroke {WHITE} stroke-width 0.7'):
                args += ['-draw', f"{style} scale {scale},{scale} text 0,{TEXT_BOTTOM} '{text}'"]
        args += ['-filter', 'box', '-resize', f'{size}x{size}!', '-write', 'mpr:icon', '-background', 'black',
                 '-alpha', 'remove', '-alpha', 'off', '-fill', NEAR_VIDEO, '-opaque', VIDEO,
                 '(', 'mpr:icon', '-alpha', 'extract', '-threshold', '50%', ')',
                 '-compose', 'copy_opacity', '-composite', '-compose', 'over', '-background', VIDEO,
                 '-alpha', 'remove', '-alpha', 'off', ')']
    args += ['-strip', '-loop', '0'] if name.endswith('.gif') else ['-strip', '-alpha', 'off', '-type', 'TrueColor']
    target = str(out / name)
    subprocess.run(args + [target if name.endswith('.gif') else 'BMP3:' + target], check=True)


def main():
    out = pathlib.Path(sys.argv[1]) if len(sys.argv) > 1 else ROOT / 'mkapp/app/resource/OSD/GOGGLE'
    (out / 'FHD').mkdir(parents=True, exist_ok=True)
    with ThreadPoolExecutor(6) as pool:
        jobs = [pool.submit(save, name, frames, size, out / folder)
                for name, frames in ICONS.items() for folder, size in (('', 36), ('FHD', 54))]
        for job in jobs:
            job.result()
    print(f'{len(jobs)} icons written to {out}')


if __name__ == '__main__':
    main()
