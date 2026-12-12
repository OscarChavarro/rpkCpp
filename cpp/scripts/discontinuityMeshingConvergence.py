#!/usr/bin/env python3
"""
Error of the direct illumination on the floor of
etc/discontinuityMeshing/squareOccluder.mgf (doc/discontinuityMeshing.md,
step DM5, as [LISC1993] figure 3).

Reads the leaf elements written by --discontinuity-meshing-elements-output
after one iteration (direct illumination only) and compares the radiance of
every floor element (z = 0) with its closed-form mean: the radiance of the
source times the floor reflectance times the point-to-polygon form factor
(Lambert's formula) of the part of the source seen from the point, the
source square minus the occluder square projected from the point onto the
source plane. The reflectance times the source radiance is calibrated on the
elements that see the whole source. Prints the number of floor elements, and
the RMS (area weighted) and maximum errors in the square |x|, |y| <= 3 (or
the half side given),
relative to the largest exact value.

    discontinuityMeshingConvergence.py ELEMENTS_FILE [HALF_SIDE_OF_THE_SQUARE, default 3]
"""
import math
import sys

SOURCE_HEIGHT = 4.0
OCCLUDER_HEIGHT = 2.0
HALF = 0.5
REGION = float(sys.argv[2]) if len(sys.argv) > 2 else 3.0
# Barycentric sample points of the mean over an element (Strang-Fix 12 points would do as well)
SAMPLES = [(i / 6.0, j / 6.0) for i in range(1, 6) for j in range(1, 6) if i + j < 6]


def rectangle_form_factor(x, y, x0, x1, y0, y1):
    """Form factor from the floor point (x, y, 0), normal +z, to the rectangle at SOURCE_HEIGHT"""
    if x1 <= x0 or y1 <= y0:
        return 0.0
    corners = [(x0, y0), (x1, y0), (x1, y1), (x0, y1)]
    vectors = []
    for cx, cy in corners:
        v = (cx - x, cy - y, SOURCE_HEIGHT)
        n = math.sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2])
        vectors.append((v[0] / n, v[1] / n, v[2] / n))
    total = 0.0
    for i in range(4):
        a = vectors[i]
        b = vectors[(i + 1) % 4]
        cross = (a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0])
        length = math.sqrt(cross[0] ** 2 + cross[1] ** 2 + cross[2] ** 2)
        angle = math.acos(max(-1.0, min(1.0, a[0] * b[0] + a[1] * b[1] + a[2] * b[2])))
        if length > 0.0:
            total += angle * cross[2] / length
    return abs(total) / (2.0 * math.pi)


def visible_form_factor(x, y):
    scale = SOURCE_HEIGHT / OCCLUDER_HEIGHT
    # Occluder projected from (x, y, 0) onto the source plane
    px0 = x + scale * (-HALF - x)
    px1 = x + scale * (HALF - x)
    py0 = y + scale * (-HALF - y)
    py1 = y + scale * (HALF - y)
    whole = rectangle_form_factor(x, y, -HALF, HALF, -HALF, HALF)
    hidden = rectangle_form_factor(x, y, max(-HALF, px0), min(HALF, px1), max(-HALF, py0), min(HALF, py1))
    return whole - hidden, whole


def main():
    elements = []
    for line in open(sys.argv[1]):
        if line.startswith('#'):
            continue
        f = [float(v) for v in line.split()]
        p = [(f[4 + 3 * k], f[5 + 3 * k], f[6 + 3 * k]) for k in range(3)]
        if all(abs(q[2]) < 1e-9 for q in p):
            elements.append((f[1], p))
    rows = []
    for radiance, p in elements:
        area = 0.5 * abs((p[1][0] - p[0][0]) * (p[2][1] - p[0][1]) - (p[2][0] - p[0][0]) * (p[1][1] - p[0][1]))
        visible = 0.0
        whole = 0.0
        for u, v in SAMPLES:
            x = p[0][0] + u * (p[1][0] - p[0][0]) + v * (p[2][0] - p[0][0])
            y = p[0][1] + u * (p[1][1] - p[0][1]) + v * (p[2][1] - p[0][1])
            fv, fw = visible_form_factor(x, y)
            visible += fv
            whole += fw
        cx = sum(q[0] for q in p) / 3.0
        cy = sum(q[1] for q in p) / 3.0
        rows.append((radiance, visible / len(SAMPLES), whole / len(SAMPLES), area, cx, cy))
    unoccluded = [r[0] / r[2] for r in rows if abs(r[1] - r[2]) < 1e-12 and r[2] > 0.0]
    unoccluded.sort()
    calibration = unoccluded[len(unoccluded) // 2]
    exact_maximum = max(calibration * r[1] for r in rows)
    sum_squares = 0.0
    sum_area = 0.0
    maximum = 0.0
    for radiance, visible, whole, area, cx, cy in rows:
        if abs(cx) > REGION or abs(cy) > REGION:
            continue
        error = abs(radiance - calibration * visible) / exact_maximum
        sum_squares += area * error * error
        sum_area += area
        maximum = max(maximum, error)
    print("%d %.6f %.6f" % (len(rows), math.sqrt(sum_squares / sum_area), maximum))


if __name__ == '__main__':
    main()
