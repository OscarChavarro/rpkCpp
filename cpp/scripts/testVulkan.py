#!/usr/bin/env python3
"""Image gate of --gpu (doc/vulkan.md, section Verification).

    scripts/testVulkan.py [--jobs N] [--capture | --frozen] [case ...]

Runs each case on the device, in the two precisions and with the two methods
(gpu-compute, rtx), and compares its image with the one of the CPU: a golden
image of etc/goldenImagesForTests, or an image that this script computes with
the CPU and the same options. Double precision has to give the CPU image
(AE 0) where the device draws the random numbers of the CPU. The other
comparisons have the limits of vulkanLimits.txt, with their reason.

It also runs what the device cannot do (REFUSALS): the program has to end with
status 1 or 2 and a message that names the reason, and write no image.

--capture keeps the images of the device in output/vulkan/frozen; --frozen
also asks that each image is the kept one (AE 0): the gate of a change that
must not alter any image. They depend on the device and its driver, so they
are not versioned.

Needs the program built, a Vulkan 1.4 device with ray queries and double
precision, NumPy, Pillow and the checkout of VITRAL (VITRAL_HOME, by default
~/VITRAL/vitral), whose scripts/imageSimilarity.py has the metrics. The exit
status is 0 when every comparison passes.
"""
import argparse
import concurrent.futures
import os
import shutil
import subprocess
import sys

VITRAL_HOME = os.environ.get("VITRAL_HOME", os.path.expanduser("~/VITRAL/vitral"))
sys.path.insert(0, os.path.join(VITRAL_HOME, "scripts"))
sys.dont_write_bytecode = True
import imageSimilarity

CPP = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
RPK = os.path.join(CPP, "testsuite/ApplicationCases/RenderparkApplication/build/rpk")
GOLDEN = os.path.join(CPP, "etc/goldenImagesForTests")
OUTPUT = os.path.join(CPP, "output/vulkan")
FROZEN = os.path.join(OUTPUT, "frozen")
LIMITS = imageSimilarity.read_limits(os.path.join(CPP, "scripts/vulkanLimits.txt"))
MODES = [(p, m) for p in ("double", "single") for m in ("gpu-compute", "rtx")]

FLOOR = ("../etc/floor_gloss.mgf --quarter-circle-divisions-lights 16"
         " --quarter-circle-divisions-reflectors 16 --camera-up 0 0 1")
VIEW_A = " --camera-position 8.16 1.99 0.81 --camera-focus -1.72 2.63 -0.44"
VIEW_B = " --camera-position 9.16 3.0 0.81 --camera-focus -2.72 1.63 -0.44"
CUBE = ("../etc/cube.mgf --raytracing-method ray-casting"
        " --camera-position 4.78 -10.7 8 --camera-focus 4.8 -1 5.62 --width 640 --height 360 ")
GALERKIN_FLOOR = (FLOOR + VIEW_A + " --iterations 9 --raytracing-method ray-casting --radiance-method galerkin"
                  " --galerkin-iteration-method parallel-jacobi --galerkin-min-element-area 1e-8"
                  " --galerkin-link-error-threshold 1e-7")
STOCHASTIC = " --raytracing-method stochastic-raytracing --stochastic-raytracing-samples-per-pixel "

# name: (options, golden image or None to compute it[, stages of the device])
CASES = {
    "10": (FLOOR + VIEW_A + " --iterations 9 --raytracing-method ray-matting --radiance-method random-walk",
           "10_floorRayMatting"),
    "11": (GALERKIN_FLOOR, "11_floorRayCasting"),
    # One sample per pixel in both: the noise of the mean of 2 M pixels
    "12": (FLOOR + VIEW_A + " --iterations 11 --raytracing-method bidirectional-path-tracing"
           " --radiance-method random-walk", "12_floorBidirectionalPathTracing"),
    # The parallel pass of the CPU draws the numbers of the device
    "13": (FLOOR + VIEW_A + " --iterations 9 --radiance-method random-walk --width 640 --height 360"
           + STOCHASTIC + "36", None),
    "14": (FLOOR + VIEW_B + " --iterations 9 --radiance-method stochastic-jacobi" + STOCHASTIC + "10",
           "14_floorStochasticRaytracingJacobi"),
    "17": (FLOOR + VIEW_B + " --iterations 9 --radiance-method stochastic-jacobi"
           " --stochastic-jacobi-importance-driven" + STOCHASTIC + "10",
           "17_floorStochasticJacobiImportance"),
    "cubeGalerkin": (CUBE + "--iterations 5 --radiance-method galerkin", None),
    "cubeJacobi": (CUBE + "--iterations 5 --radiance-method stochastic-jacobi", None),
    "cubeRandomWalk": (CUBE + "--iterations 5 --radiance-method random-walk", None),
    "cubeMeshing": (CUBE + "--iterations 1 --radiance-method discontinuity-meshing", None),
    "cubePhotonMap": (CUBE + "--iterations 5 --radiance-method photon-map", None),
    # The Galerkin solve on the device; with "radiance" the
    # CPU makes the image, with "all" the device does
    "11solve": (GALERKIN_FLOOR, "11_floorRayCasting", "all"),
    "cubeSolve": (CUBE + "--iterations 11 --radiance-method galerkin", None, "all"),
    "officeSolve": ("../etc/office2/office2.mgf --raytracing-method ray-casting --iterations 4"
                    " --radiance-method galerkin --galerkin-iteration-method parallel-jacobi"
                    " --camera-position 1.43 5.89 2 --camera-focus 4.11 -3.7 0.7"
                    " --width 640 --height 360", None, "radiance"),
    # The other place of the solution: "all" keeps it on the device by default,
    # and "radiance" does not
    "cubeSolveRead": (CUBE + "--iterations 11 --radiance-method galerkin --gpu-solution-transfer cpu", None, "all"),
    "cubeSolveKept": (CUBE + "--iterations 11 --radiance-method galerkin --gpu-solution-transfer gpu", None, "radiance"),
}

SOLVE = CUBE + "--iterations 11 --radiance-method galerkin --gpu"
# name: (options, text of the message[, environment])
REFUSALS = {
    "noDevice": (SOLVE, "there is no usable Vulkan 1.4 device", {"VK_DRIVER_FILES": os.devnull}),
    "unknownDevice": (SOLVE + " --gpu-device noSuchDevice", "no usable Vulkan 1.4 device 'noSuchDevice'"),
    # The tables of the elements and of the links grow while the solve runs
    "memoryOfElements": (SOLVE + " --gpu-memory-limit 1", "do not fit in the device"),
    "memoryOfTheSecondIteration": (SOLVE + " --gpu-memory-limit 3", "do not fit in the device"),
    "memoryOfLinks": (SOLVE + " --gpu-memory-limit 5", "of the links do not fit in the device"),
    "gaussSeidel": (SOLVE + " --galerkin-iteration-method gauss-seidel", "gauss-seidel"),
    "southwell": (SOLVE + " --galerkin-iteration-method southwell", "southwell"),
    "otherRadianceMethod": (CUBE + "--iterations 1 --radiance-method random-walk --gpu --gpu-stages radiance",
                            "only --radiance-method galerkin runs on the GPU"),
    "transferWithoutSolve": (SOLVE + " --gpu-stages raytracing --gpu-solution-transfer gpu", "--gpu-solution-transfer"),
    "oldName": (CUBE + "--iterations 1 --radiance-method galerkin --vulkan", "--gpu"),
}


def refuse(name):
    """@return the name, whether the program refused the options, and its message"""
    options, expected = REFUSALS[name][:2]
    environment = dict(os.environ, **(REFUSALS[name][2] if len(REFUSALS[name]) > 2 else {}))
    image = os.path.join(OUTPUT, name + ".png")
    if os.path.exists(image):
        os.remove(image)
    result = subprocess.run([RPK] + options.split() + ["--threads", "2", "--raytracing-image-output", image],
                            cwd=CPP, env=environment, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                            universal_newlines=True)
    with open(os.path.join(OUTPUT, name + ".log"), "w") as log:
        log.write(result.stdout)
    lines = [line for line in result.stdout.splitlines() if expected.lower() in line.lower()]
    passed = result.returncode in (1, 2) and bool(lines) and not os.path.exists(image)
    return name, passed, "status %d: %s" % (result.returncode, lines[-1] if lines else "no message with '%s'" % expected)


def render(name, options, image, threads):
    """@return None, or what went wrong"""
    if os.path.exists(image):
        os.remove(image)    # a run that fails must not leave the image of another
    with open(os.path.join(OUTPUT, name + ".log"), "w") as log:
        status = subprocess.run([RPK] + options.split() + ["--threads", str(threads), "--raytracing-image-output", image],
                                cwd=CPP, stdout=log, stderr=subprocess.STDOUT).returncode
    if status != 0 or not os.path.exists(image):
        return "rpk ended with status %d, see output/vulkan/%s.log" % (status, name)
    return None


def run(case, precision, method, reference, arguments, threads):
    name = "%s.%s.%s" % (case, precision, method)
    image = os.path.join(OUTPUT, name + ".png")
    frozen = os.path.join(FROZEN, name + ".png")
    stages = CASES[case][2] if len(CASES[case]) > 2 else "raytracing"
    problem = render(name, CASES[case][0] + " --gpu --gpu-stages %s --gpu-precision %s --gpu-method %s"
                     % (stages, precision, method), image, threads)
    if problem:
        return name, False, problem
    limits = LIMITS["%s/%s" % (case, precision)]
    measures = imageSimilarity.measure(image, reference)
    passed = imageSimilarity.check(measures, limits)
    text = imageSimilarity.describe(measures, limits)
    if arguments.frozen:
        if not os.path.exists(frozen):
            return name, False, text + "; no frozen image (--capture)"
        changed = imageSimilarity.measure(image, frozen).get("ae")
        passed = passed and changed == 0
        text += "; against the frozen image ae %d" % changed
    if arguments.capture and passed:
        shutil.copyfile(image, frozen)
        text += "; captured"
    return name, passed, text


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--jobs", type=int, default=6, help="programs at the same time")
    group = parser.add_mutually_exclusive_group()
    group.add_argument("--capture", action="store_true", help="keep the images of the device")
    group.add_argument("--frozen", action="store_true", help="ask for the kept images")
    parser.add_argument("cases", nargs="*", metavar="case", help=" ".join(list(CASES) + list(REFUSALS)))
    arguments = parser.parse_args()
    unknown = [case for case in arguments.cases if case not in CASES and case not in REFUSALS]
    if unknown:
        parser.error("unknown case: " + " ".join(unknown))
    if not os.access(RPK, os.X_OK):
        parser.error("needs %s (scripts/compile.sh)" % RPK)
    os.makedirs(FROZEN, exist_ok=True)
    names = arguments.cases or list(CASES) + list(REFUSALS)
    cases = [name for name in names if name in CASES]
    # More than one: the parallel passes of the CPU are the ones of the device
    threads = max(2, (os.cpu_count() or 2) // arguments.jobs)
    failures = 0
    with concurrent.futures.ThreadPoolExecutor(arguments.jobs) as pool:
        references = {}
        for case in cases:
            golden = CASES[case][1]
            image = os.path.join(GOLDEN, golden + ".png") if golden else os.path.join(OUTPUT, case + ".cpu.png")
            references[case] = (image, None if golden else pool.submit(render, case + ".cpu", CASES[case][0], image, threads))
        results = []
        for case in cases:
            image, pending = references[case]
            problem = pending.result() if pending else None
            if problem:
                print("FAIL %s: reference: %s" % (case, problem))
                failures += 1
                continue
            results += [pool.submit(run, case, p, m, image, arguments, threads) for p, m in MODES]
        results += [pool.submit(refuse, name) for name in names if name in REFUSALS]
        for result in results:
            name, passed, text = result.result()
            print("%s %-34s %s" % ("pass" if passed else "FAIL", name, text), flush=True)
            failures += not passed
    print("Test passed." if failures == 0 else "%d check(s) failed." % failures)
    return 1 if failures else 0


if __name__ == "__main__":
    sys.exit(main())
