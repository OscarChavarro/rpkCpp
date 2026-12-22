#!/usr/bin/env node
// Prepares VITRAL for the TypeScript port; scripts/compile.sh runs it before
// npm install.
//
// VITRAL is not copied into this repository: @vitral/base and @vitral/fs are
// the packages of the TypeScript port of a checkout of VITRAL, VITRAL_HOME
// (the environment variable; by default ~/VITRAL/vitral).
//
// - A missing VITRAL_HOME is cloned there from GitHub with git, as a partial
//   clone of the folders that are asked for; in a checkout made that way, the
//   folders that are missing are added to it.
// - There is no pinned version of VITRAL: a clean build (one without the link
//   typescript/vitral, that scripts/clean.sh removes) brings the checkout to
//   the latest commit of the main branch of its origin, with git fetch and a
//   fast-forward merge, and runs npm ci in it when that changes its
//   package-lock.json. A checkout that is not on main, that has changes in
//   its tracked files or that has commits that are not in origin's main is
//   used as it is, and so is any checkout when git fetch fails. The
//   environment variable VITRAL_UPDATE=OFF turns the update off.
// - The packages are built in the checkout (npm ci when it has no
//   node_modules, then the incremental build of @vitral/base and @vitral/fs),
//   and typescript/vitral, the link that the workspaces depend on
//   ("file:../vitral/base"), points to its typescript folder.
import { spawnSync } from "node:child_process";
import { existsSync, lstatSync, mkdirSync, readlinkSync, symlinkSync, unlinkSync } from "node:fs";
import { homedir } from "node:os";
import { dirname, join, resolve } from "node:path";
import { fileURLToPath } from "node:url";

const GIT_URL = "https://github.com/OscarChavarro/vitral.git";
const FOLDERS = ["typescript/base", "typescript/fs", "typescript/webgl"];
const typescriptDir = resolve(dirname(fileURLToPath(import.meta.url)), "..");
const vitralHome = resolve(process.env.VITRAL_HOME || join(homedir(), "VITRAL", "vitral"));

function run(command, args, cwd) {
    const result = spawnSync(command, args, { cwd, encoding: "utf8" });
    return { status: result.status, output: `${result.stdout || ""}${result.stderr || ""}`.trim() };
}

function runOrFail(command, args, cwd) {
    const result = spawnSync(command, args, { cwd, stdio: "inherit" });
    if (result.status !== 0) {
        console.error(
            `VITRAL: ${command} ${args.join(" ")} failed in ${cwd}. Clone ${GIT_URL} by hand and give its ` +
                "folder with the environment variable VITRAL_HOME.",
        );
        process.exit(1);
    }
}

const missing = () => FOLDERS.filter((folder) => !existsSync(join(vitralHome, folder)));
if (missing().length > 0) {
    if (!existsSync(vitralHome)) {
        console.log(`VITRAL: cloning ${GIT_URL} into ${vitralHome}`);
        mkdirSync(dirname(vitralHome), { recursive: true });
        runOrFail("git", ["clone", "--filter=blob:none", "--sparse", GIT_URL, vitralHome], dirname(vitralHome));
        runOrFail("git", ["sparse-checkout", "init", "--cone"], vitralHome);
        runOrFail("git", ["sparse-checkout", "set", ...FOLDERS], vitralHome);
    } else if (run("git", ["config", "--get", "core.sparseCheckout"], vitralHome).output === "true") {
        console.log(`VITRAL: adding ${missing().join(" ")} to the checkout ${vitralHome}`);
        runOrFail("git", ["sparse-checkout", "add", ...missing()], vitralHome);
    } else {
        console.error(
            `VITRAL: ${vitralHome} has no ${missing().join(" ")}. Give the folder of a checkout of ${GIT_URL} ` +
                "with the environment variable VITRAL_HOME.",
        );
        process.exit(1);
    }
}

const link = join(typescriptDir, "vitral");
const linkExists = () => {
    try {
        lstatSync(link);
        return true;
    } catch {
        return false;
    }
};
const git = (...args) => run("git", args, vitralHome);

// Returns null when the checkout was brought to the latest main, or why it was not
function updateCheckout() {
    const branch = git("symbolic-ref", "--quiet", "--short", "HEAD");
    if (branch.status !== 0 || branch.output !== "main") {
        return "the checkout is not on its main branch";
    }
    const changes = git("status", "--porcelain", "--untracked-files=no");
    if (changes.status !== 0 || changes.output !== "") {
        return "the checkout has local changes";
    }
    console.log(`VITRAL: fetching the latest main of the origin of ${vitralHome}`);
    // The fetch only writes FETCH_HEAD: the remote-tracking branches are left alone
    const fetch = git("fetch", "--quiet", "--refmap=", "origin", "main");
    const latest = git("rev-parse", "--verify", "--quiet", "FETCH_HEAD^{commit}");
    if (fetch.status !== 0 || latest.status !== 0) {
        return `git fetch origin main failed: ${fetch.output}`;
    }
    if (git("merge-base", "--is-ancestor", "HEAD", latest.output).status !== 0) {
        return "the checkout has commits that are not in origin's main";
    }
    const before = git("rev-parse", "HEAD").output;
    const merge = git("merge", "--ff-only", "--quiet", latest.output);
    if (merge.status !== 0) {
        return `git merge --ff-only failed: ${merge.output}`;
    }
    if (git("diff", "--quiet", before, "HEAD", "--", "typescript/package-lock.json").status !== 0) {
        runOrFail("npm", ["ci", "--no-audit", "--no-fund"], join(vitralHome, "typescript"));
    }
    return null;
}

const update = !["OFF", "0", "FALSE", "NO", "N"].includes((process.env.VITRAL_UPDATE || "ON").toUpperCase());
if (update && !linkExists() && existsSync(join(vitralHome, ".git"))) {
    const notUpdated = updateCheckout();
    if (notUpdated !== null) {
        console.log(`VITRAL: not updated, ${notUpdated}`);
    }
}

const head = git("log", "-1", "--format=%h %s");
if (head.status === 0) {
    console.log(`VITRAL: ${vitralHome} at ${head.output}`);
}

const vitralTypescript = join(vitralHome, "typescript");
if (!existsSync(join(vitralTypescript, "node_modules"))) {
    runOrFail("npm", ["ci", "--no-audit", "--no-fund"], vitralTypescript);
}
runOrFail("npm", ["run", "--workspace", "@vitral/base", "build"], vitralTypescript);
runOrFail("npm", ["run", "--workspace", "@vitral/fs", "build"], vitralTypescript);

let linked = false;
try {
    linked = lstatSync(link).isSymbolicLink() && resolve(typescriptDir, readlinkSync(link)) === vitralTypescript;
    if (!linked) {
        unlinkSync(link);
    }
} catch {
    linked = false;
}
if (!linked) {
    symlinkSync(vitralTypescript, link, "dir");
}
