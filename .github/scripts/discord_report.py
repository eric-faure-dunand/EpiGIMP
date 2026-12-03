import json
import os
import re
import sys
import urllib.error
import urllib.request
import xml.etree.ElementTree as ET
from datetime import datetime, timezone
from pathlib import Path

GREEN = 0x2ECC71
RED = 0xE74C3C
OS_ORDER = ["Linux", "Windows"]
OS_ICONS = {"Linux": "🐧", "Windows": "🪟"}
TEST_ICONS = {"pass": "✅", "fail": "❌", "skip": "⏭️"}
DESCRIPTION_LIMIT = 4000
MESSAGE_LIMIT = 5800
DETAIL_LIMIT = 700
LOG_LIMIT = 1500
LOG_LINES = 25
TRUNCATED = "\n… tronqué, voir le run GitHub"

REPO = os.environ.get("GITHUB_REPOSITORY", "").split("/")[-1]
WORKSPACE_RE = re.compile(
    r"(?:[A-Za-z]:)?[\\/](?:[^\s\\/]+[\\/])*?" + re.escape(REPO) + r"[\\/]" + re.escape(REPO) + r"[\\/]"
) if REPO else None
DIAGNOSTIC_RE = re.compile(r"\b(?:fatal error|error|warning)(?: [A-Z]+\d+)?:|undefined reference")
VCXPROJ_RE = re.compile(r"\s*\[[^\]]*\.vcxproj\]\s*$")
SEPARATOR_RE = re.compile(r"^([-.=~])\1{20,}$")
NOISE_RE = re.compile(
    r"^(?:Filters: |Randomness seeded to: |test cases: |assertions: |Run with -\? for options"
    r"|.* is a Catch2 v[\d.]+ host application\.)"
)


def strip_paths(text):
    return WORKSPACE_RE.sub("", text) if WORKSPACE_RE else text


def escape(text):
    return re.sub(r"([*_~`|\\])", r"\\\1", text)


def clip(text, limit):
    return text if len(text) <= limit else text[: limit - 1] + "…"


def code_block(text, limit):
    text = text.strip()
    if not text:
        return ""
    return "```\n" + clip(text.replace("```", "'''"), limit) + "\n```"


def read_lines(path):
    if not path.exists():
        return []
    return path.read_text(encoding="utf-8", errors="replace").splitlines()


def log_tail(path):
    return "\n".join(strip_paths(line.rstrip()) for line in read_lines(path)[-15:])


def diagnostics(path):
    found = []
    for line in read_lines(path):
        if DIAGNOSTIC_RE.search(line):
            line = strip_paths(VCXPROJ_RE.sub("", line)).strip()
            if line not in found:
                found.append(line)
    return "\n".join(found[:LOG_LINES]) if found else log_tail(path)


def failure_detail(output, message):
    lines = []
    in_header = False
    header_lines = 0
    skip_location = False
    for raw in output.splitlines():
        line = raw.rstrip()
        stripped = line.strip()
        if SEPARATOR_RE.match(stripped):
            if stripped.startswith("-"):
                skip_location = in_header
                in_header = not in_header
                header_lines = 0
            continue
        if NOISE_RE.match(stripped):
            continue
        if in_header:
            header_lines += 1
            if header_lines > 1:
                lines.append("▸ " + stripped)
            continue
        if skip_location and stripped:
            skip_location = False
            continue
        lines.append(strip_paths(line))
    text = re.sub(r"\n{3,}", "\n\n", "\n".join(lines)).strip()
    return text or message or "Échec sans détail"


def parse_tests(path):
    if not path.exists():
        return None
    try:
        root = ET.parse(path).getroot()
    except ET.ParseError:
        return None
    tests = []
    for case in root.iter("testcase"):
        status = case.get("status", "")
        failure = case.find("failure")
        skipped = case.find("skipped")
        detail = failure if failure is not None else skipped
        if status == "run" and failure is None:
            state = "pass"
        elif status == "disabled" or (skipped is not None and "SKIP_RETURN_CODE" in skipped.get("message", "")):
            state = "skip"
        else:
            state = "fail"
        tests.append({
            "name": case.get("name", "?"),
            "state": state,
            "output": case.findtext("system-out") or "",
            "message": detail.get("message", "") if detail is not None else status,
        })
    return tests


def split_name(name):
    if " : " in name:
        category, label = name.split(" : ", 1)
        return category.strip(), label.strip()
    return "Autres", name


def test_chunks(tests):
    groups = {}
    for test in tests:
        category, label = split_name(test["name"])
        groups.setdefault(category, []).append((label, test))
    ordered = sorted(groups.items(), key=lambda group: all(test["state"] != "fail" for _, test in group[1]))
    chunks = []
    for category, items in ordered:
        chunks.append(f"\n**{escape(category)}**")
        for label, test in sorted(items, key=lambda item: item[1]["state"] != "fail"):
            chunk = f"{TEST_ICONS[test['state']]} {escape(label)}"
            if test["state"] == "fail":
                chunk += "\n" + code_block(failure_detail(test["output"], test["message"]), DETAIL_LIMIT)
            chunks.append(chunk)
    return chunks


def fit(chunks, limit):
    full = "\n".join(chunks)
    if len(full) <= limit:
        return full
    text = ""
    for chunk in chunks:
        candidate = f"{text}\n{chunk}" if text else chunk
        if len(candidate) > limit - len(TRUNCATED):
            break
        text = candidate
    return text + TRUNCATED


def report(title, ok, summary, description):
    return {"title": title, "ok": ok, "summary": summary, "description": description}


def os_report(name, directory):
    title = f"{OS_ICONS.get(name, '💻')} {name}"
    if directory is None or not (directory / "status.json").exists():
        text = "❌ Aucun résultat (job annulé ou planté)"
        return report(title, False, text, text)
    status = json.loads((directory / "status.json").read_text(encoding="utf-8"))
    if status.get("configure") != "success":
        if status.get("configure") == "failure":
            detail = "**Configuration CMake** ❌\n" + code_block(log_tail(directory / "configure.log"), LOG_LIMIT)
        else:
            detail = "❌ Le job s'est arrêté avant la configuration CMake"
        return report(title, False, "Configuration CMake ❌", detail)
    if status.get("build") != "success":
        detail = (
            "**Compilation** ❌\n"
            + code_block(diagnostics(directory / "build.log"), LOG_LIMIT)
            + "\n**Tests** ⏭️ non lancés"
        )
        return report(title, False, "Compilation ❌\nTests ⏭️ non lancés", detail)
    tests = parse_tests(directory / "junit.xml")
    if not tests:
        return report(
            title, False, "Compilation ✅\nTests ❌ aucun rapport",
            "**Compilation** ✅ sans warning\n**Tests** ❌ aucun rapport de tests",
        )
    passed = sum(test["state"] == "pass" for test in tests)
    ok = status.get("tests") == "success" and all(test["state"] != "fail" for test in tests)
    tests_line = f"{'✅' if ok else '❌'} {passed}/{len(tests)}"
    header = f"**Compilation** ✅ sans warning\n**Tests** {tests_line}"
    return report(
        title, ok, f"Compilation ✅\nTests {tests_line}",
        fit([header] + test_chunks(tests), DESCRIPTION_LIMIT),
    )


def embed_size(embed):
    size = len(embed.get("title", "")) + len(embed.get("description", ""))
    return size + sum(len(field["name"]) + len(field["value"]) for field in embed.get("fields", []))


def batches(embeds):
    batch, size = [], 0
    for embed in embeds:
        current = embed_size(embed)
        if batch and (size + current > MESSAGE_LIMIT or len(batch) == 10):
            yield batch
            batch, size = [], 0
        batch.append(embed)
        size += current
    if batch:
        yield batch


def post(webhook, embeds):
    body = json.dumps({"username": "EpiGIMP CI", "embeds": embeds, "allowed_mentions": {"parse": []}}).encode()
    request = urllib.request.Request(
        webhook, data=body, headers={"Content-Type": "application/json", "User-Agent": "EpiGIMP-CI"}
    )
    with urllib.request.urlopen(request, timeout=30):
        pass


def main():
    root = Path(sys.argv[1] if len(sys.argv) > 1 else "results")
    directories = {path.name.removeprefix("results-"): path for path in root.glob("results-*") if path.is_dir()}
    names = OS_ORDER + sorted(set(directories) - set(OS_ORDER))
    reports = [os_report(name, directories.get(name)) for name in names]
    ok = all(entry["ok"] for entry in reports)
    color = GREEN if ok else RED
    env = os.environ.get

    lines = [
        f"`{env('HEAD_REF') or '?'}` → `{env('BASE_REF') or '?'}`",
        f"Commit `{(env('HEAD_SHA') or '?')[:7]}` · par **{escape(env('PR_AUTHOR') or '?')}**",
    ]
    if env("RUN_URL"):
        lines.append(f"[Voir le run sur GitHub]({env('RUN_URL')})")
    header = {
        "title": clip(f"{'✅ CI OK' if ok else '❌ CI en échec'} — PR #{env('PR_NUMBER') or '?'} · {env('PR_TITLE') or ''}", 256),
        "color": color,
        "description": "\n".join(lines),
        "fields": [{"name": entry["title"], "value": entry["summary"], "inline": True} for entry in reports],
        "timestamp": datetime.now(timezone.utc).isoformat(),
    }
    if env("PR_URL"):
        header["url"] = env("PR_URL")
    embeds = [header] + [
        {"title": entry["title"], "color": GREEN if entry["ok"] else RED, "description": entry["description"]}
        for entry in reports
    ]

    webhook = env("DISCORD_WEBHOOK")
    if not webhook:
        print("::error::Secret DISCORD_WEBHOOK manquant")
        return 1
    sent = 0
    for batch in batches(embeds):
        try:
            post(webhook, batch)
        except urllib.error.HTTPError as error:
            print(f"::error::Discord a refusé le message ({error.code}) : {error.read().decode(errors='replace')}")
            return 1
        except urllib.error.URLError as error:
            print(f"::error::Envoi Discord impossible : {error.reason}")
            return 1
        sent += 1
    print(f"Rapport envoyé sur Discord ({sent} message(s)), CI {'OK' if ok else 'en échec'}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
