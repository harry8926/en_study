#!/usr/bin/env python3
"""Draw the background pictures of the five themes into client/res/themes.

Needs Python 3 with Pillow. The base color of each picture is the page color of
the theme in client/src/ui/themes.h. STRENGTH keeps the shapes faint so that text
on the page stays easy to read. Rebuild the client after changing a picture.
"""
import math
import multiprocessing
import random
from pathlib import Path

from PIL import Image, ImageDraw

WIDTH, HEIGHT = 1920, 1200
SMOOTH = 2  # drawn larger, then reduced for smooth edges
OUTPUT = Path(__file__).resolve().parent.parent / 'client' / 'res' / 'themes'

THEMES = {  # page color, shape color, second shape color
    'light': (0xF6F7FC, 0x5942CA, 0x7655E7),
    'dark': (0x10121B, 0xC3B5FF, 0x6750CC),
    'ocean': (0xEAF5FB, 0x08679C, 0x00818F),
    'forest': (0x10231F, 0x85E6BB, 0x357D51),
    'rose': (0xFFF3F5, 0xA42A60, 0xBF4262),
}


def rgb(value):
    return value >> 16, value >> 8 & 255, value & 255


class Picture:
    def __init__(self, name):
        self.name = name
        self.page, self.first, self.second = map(rgb, THEMES[name])
        self.image = Image.new('RGB', (WIDTH * SMOOTH, HEIGHT * SMOOTH), self.page)
        self.random = random.Random(name)

    def shape(self, strength, draw, color=None):
        """Mix one shape into the picture. strength is 0 to 1."""
        mask = Image.new('L', self.image.size, 0)
        draw(ImageDraw.Draw(mask))
        mask = mask.point(lambda value: round(value * strength))
        self.image.paste(Image.new('RGB', self.image.size, color or self.first), (0, 0), mask)

    def circle(self, x, y, radius, strength, color=None, line=0):
        box = [(x - radius) * SMOOTH, (y - radius) * SMOOTH, (x + radius) * SMOOTH, (y + radius) * SMOOTH]
        if line:
            self.shape(strength, lambda d: d.ellipse(box, outline=255, width=line * SMOOTH), color)
        else:
            self.shape(strength, lambda d: d.ellipse(box, fill=255), color)

    def polygon(self, points, strength, color=None):
        points = [(x * SMOOTH, y * SMOOTH) for x, y in points]
        self.shape(strength, lambda d: d.polygon(points, fill=255), color)

    def ground(self, height, strength, color=None):
        """Fill everything below the line height(x)."""
        line = [(x, height(x)) for x in range(0, WIDTH + 8, 8)]
        self.polygon(line + [(WIDTH, HEIGHT), (0, HEIGHT)], strength, color)

    def save(self):
        OUTPUT.mkdir(parents=True, exist_ok=True)
        small = self.image.resize((WIDTH, HEIGHT), Image.LANCZOS)
        small.quantize(256, dither=0).save(OUTPUT / (self.name + '.png'), optimize=True)


def light():
    """Large soft circles like those on the start card, with sound rings and dots."""
    p = Picture('light')
    p.circle(1790, 60, 430, .045)
    p.circle(1500, -60, 300, .04, p.second)
    p.circle(420, 1180, 380, .045, p.second)
    p.circle(1840, 1130, 330, .05)
    for radius in (400, 470, 540):
        p.circle(1840, 1130, radius, .07, line=3)
    for row in range(6):
        for column in range(9):
            p.circle(700 + column * 34, 1010 + row * 34, 4, .13)
    return p


def dark():
    """A night sky with a moon and hills."""
    p = Picture('dark')
    for _ in range(150):
        p_x, p_y = p.random.uniform(0, WIDTH), p.random.uniform(0, HEIGHT * .8)
        p.circle(p_x, p_y, p.random.choice((1.2, 1.6, 2.4)), p.random.uniform(.15, .4))
    for radius, strength in ((210, .03), (150, .04)):
        p.circle(1720, 190, radius, strength)
    moon = Image.new('L', p.image.size, 0)
    d = ImageDraw.Draw(moon)
    for x, y, value in ((1720, 190, 255), (1760, 165, 0)):
        d.ellipse([(x - 85) * SMOOTH, (y - 85) * SMOOTH, (x + 85) * SMOOTH, (y + 85) * SMOOTH], fill=value)
    p.image.paste(Image.new('RGB', p.image.size, p.first), (0, 0), moon.point(lambda v: round(v * .2)))
    p.ground(lambda x: 1010 + 60 * math.sin(x / 260) + 25 * math.sin(x / 97), .10, p.second)
    p.ground(lambda x: 1090 + 45 * math.sin(x / 190 + 2) + 15 * math.sin(x / 71), .13, p.second)
    return p


def ocean():
    """Waves at the bottom and bubbles above them."""
    p = Picture('ocean')
    for level, size, length, start, color in ((870, 34, 230, 0, p.first), (945, 30, 190, 1.7, p.second),
                                              (1020, 28, 210, 3.1, p.first), (1100, 24, 170, 4.4, p.second)):
        p.ground(lambda x: level + size * math.sin(x / length * 1.6 + start), .03, color)
    for x, y, radius in ((1760, 700, 46), (1690, 590, 26), (1810, 500, 34), (1730, 390, 16), (1850, 300, 22),
                         (1780, 180, 60), (560, 780, 30), (620, 690, 16), (1180, 800, 20), (1220, 60, 28),
                         (900, 50, 14)):
        p.circle(x, y, radius, .05)
        p.circle(x, y, radius, .10, line=3)
        p.circle(x - radius * .35, y - radius * .35, max(3, radius * .14), .10)
    return p


def forest():
    """Rows of fir trees in front of hills."""
    p = Picture('forest')
    p.circle(1660, 210, 130, .05)
    p.ground(lambda x: 860 + 70 * math.sin(x / 300 + 1), .05)
    for base, size, step, strength in ((1010, 190, 92, .05), (1110, 230, 120, .07), (1215, 260, 150, .09)):
        x = -40
        while x < WIDTH + 80:
            tall = size * p.random.uniform(.75, 1.2)
            wide = tall * .24

            def tree(d, x=x, tall=tall, wide=wide, base=base):
                for part, spread in ((1, .45), (.78, .72), (.54, 1)):
                    top, bottom = base - tall * part, base - tall * (part - .42 if part > .6 else .08)
                    d.polygon([(x * SMOOTH, top * SMOOTH), ((x - wide * spread) * SMOOTH, bottom * SMOOTH),
                               ((x + wide * spread) * SMOOTH, bottom * SMOOTH)], fill=255)
                d.rectangle([(x - tall * .025) * SMOOTH, (base - tall * .1) * SMOOTH, (x + tall * .025) * SMOOTH,
                             (base + 40) * SMOOTH], fill=255)

            p.shape(strength, tree, p.second if strength < .08 else p.first)
            x += step * p.random.uniform(.8, 1.2)
        p.ground(lambda x: base - 8 + 10 * math.sin(x / 150), strength, p.second)
    return p


def rose():
    """Blossoms in the corners and falling petals."""
    p = Picture('rose')

    def petal(x, y, length, width, angle, strength, color=None):
        points = []
        for step in range(49):
            t = 2 * math.pi * step / 48
            along, across = length * (1 - math.cos(t)) / 2, width * math.sin(t) * (.6 + .4 * -math.cos(t))
            points.append((x + along * math.cos(angle) - across * math.sin(angle),
                           y + along * math.sin(angle) + across * math.cos(angle)))
        p.polygon(points, strength, color)

    for x, y, size, turn in ((1790, 110, 210, .2), (1800, 1090, 270, .5), (430, 1110, 180, .9), (1480, 20, 110, .1)):
        for ring, strength in ((1, .035), (.66, .035), (.36, .04)):
            for index in range(6):
                petal(x, y, size * ring, size * ring * .42, turn + ring * 2 + index * math.pi / 3, strength,
                      p.first if index % 2 else p.second)
        p.circle(x, y, size * .09, .07)
    for _ in range(26):
        petal(p.random.uniform(300, WIDTH), p.random.uniform(0, HEIGHT), p.random.uniform(24, 46),
              p.random.uniform(8, 13), p.random.uniform(0, 6.3), p.random.uniform(.05, .09), p.second)
    return p


def make(draw):
    draw().save()


if __name__ == '__main__':
    with multiprocessing.Pool(3) as pool:
        pool.map(make, (dark, forest, rose, ocean, light), chunksize=1)
