#!/usr/bin/env python3
"""
Writes etc/vulkanShaders/renderPark/galerkinBasis.glsl from the C++ of the
Galerkin bases of VITRAL (hierarchicalModel/BasisQuadGalerkin.cpp and
BasisTriGalerkin.cpp): the same constants and the same operations in the same
order, so the device evaluates the radiance of an element as the CPU does.

  cpp/rpkVulkan/scripts/galerkinBasis.py           rewrite the GLSL file
  cpp/rpkVulkan/scripts/galerkinBasis.py --check   fail when it is out of date

The checkout of VITRAL is VITRAL_HOME (by default ~/VITRAL/vitral).
"""
import os
import re
import sys

ROOT = os.path.realpath(os.path.join(os.path.dirname(__file__), '..', '..', '..'))
OUTPUT = os.path.join(ROOT, 'etc', 'vulkanShaders', 'renderPark', 'galerkinBasis.glsl')
VITRAL = os.environ.get('VITRAL_HOME', os.path.expanduser('~/VITRAL/vitral'))
SOURCES = os.path.join(VITRAL, 'cpp', 'base', 'src', 'main', 'vsdk', 'toolkit', 'render',
                       'globalIllumination', 'galerkin', 'hierarchicalModel')
BASIS_SIZE = 10


def functions(fileName, prefix):
    with open(os.path.join(SOURCES, fileName)) as stream:
        source = stream.read()
    found = {}
    pattern = r'%s(\d)\(double[^)]*\)\s*\{\s*return(.*?);' % re.escape(prefix)
    for match in re.finditer(pattern, source, re.S):
        expression = ' '.join(match.group(2).split())
        expression = re.sub(r'(?<![\w.])(\d+\.\d+)', r'real(\1LF)', expression)
        expression = re.sub(r'\* 1(?![\w.])', '* real(1.0)', expression)
        found[int(match.group(1))] = expression
    if sorted(found) != list(range(BASIS_SIZE)):
        sys.exit('galerkinBasis: %s does not have the functions 0 to %d' % (fileName, BASIS_SIZE - 1))
    return found


def emit(lines, name, expressions, fileName):
    lines.append('// From %s' % fileName)
    lines.append('real %s(int i, real u, real v)' % name)
    lines.append('{')
    lines.append('    precise real value = real(0.0);')
    lines.append('    switch ( i ) {')
    for i in range(BASIS_SIZE):
        lines.append('        case %d: value = %s; break;' % (i, expressions[i]))
    lines.append('    }')
    lines.append('    return value;')
    lines.append('}')
    lines.append('')


def generate():
    lines = [
        '#ifndef RPK_GALERKIN_BASIS_GLSL',
        '#define RPK_GALERKIN_BASIS_GLSL',
        '',
        '#include "common/real.glsl"',
        '',
        '// The orthonormal bases of the Galerkin radiance on a quadrilateral and on a',
        '// triangle, written by cpp/rpkVulkan/scripts/galerkinBasis.py from the C++ of',
        '// VITRAL: same constants, same operations in the same order. Do not edit: run',
        '// the script.',
        '',
    ]
    emit(lines, 'galerkinQuadrilateralBasis', functions('BasisQuadGalerkin.cpp', 'BasisQuadGalerkin::qg'),
         'BasisQuadGalerkin.cpp')
    emit(lines, 'galerkinTriangleBasis', functions('BasisTriGalerkin.cpp', 'BasisTriGalerkin::tg'),
         'BasisTriGalerkin.cpp')
    lines.append('#endif')
    return '\n'.join(lines) + '\n'


def main(argv):
    text = generate()
    if '--check' in argv:
        current = open(OUTPUT).read() if os.path.exists(OUTPUT) else ''
        if current != text:
            print('galerkinBasis: %s is out of date' % OUTPUT)
            return 1
        print('galerkinBasis: up to date')
        return 0
    with open(OUTPUT, 'w') as stream:
        stream.write(text)
    print('galerkinBasis: %s written' % OUTPUT)
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv))
