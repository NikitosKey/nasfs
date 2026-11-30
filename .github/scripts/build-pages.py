"""Build a Pages artifact from the documentation in origin branches and tags."""

import argparse
import html
import shutil
import subprocess
import tarfile
import tempfile
from pathlib import Path
from urllib.parse import quote


ORIGIN = "refs/remotes/origin/"
TAGS = "refs/tags/"


def git(*args):
    return subprocess.check_output(["git", *args], text=True).strip()


def snapshots():
    refs = git(
        "for-each-ref", "--format=%(refname) %(objectname) %(symref)", ORIGIN, TAGS
    )
    for line in refs.splitlines():
        ref, object_id, *symref = line.split()
        if symref:
            continue
        is_tag = ref.startswith(TAGS)
        name = ref.removeprefix(TAGS if is_tag else ORIGIN)
        # Git forbids literal '~' in refs. Use it to escape filename bytes
        # without relying on the web server's handling of encoded slashes.
        safe_name = quote(name, safe="/").replace("%", "~")
        if is_tag:
            label, destination = f"Tag {name}", f"versions/{safe_name}"
        else:
            label, destination = f"Branch {name}", {
                "main": "main",
                "develop": "dev",
            }.get(name, f"branches/{safe_name}")
        yield label, destination, object_id


def build_snapshot(object_id, destination):
    with tempfile.TemporaryDirectory(prefix="nasfs-pages-build-") as scratch:
        source = Path(scratch) / "source"
        source.mkdir()
        archive = Path(scratch) / "source.tar"
        subprocess.run(["git", "archive", "-o", archive, object_id], check=True)
        with tarfile.open(archive) as contents:
            contents.extractall(source, filter="data")
        build = Path(scratch) / "build"
        subprocess.run(
            ["cmake", "-S", source, "-B", build, "-DNASFS_DOCS_ONLY=ON"],
            check=True,
        )
        subprocess.run(["cmake", "--build", build, "--target", "docs"], check=True)
        shutil.copytree(build / "docs/html", destination)


def write_index(destination, entries):
    links = "\n".join(
        f'    <li><a href="{html.escape(path)}/index.html">{html.escape(label)}</a></li>'
        for label, path in entries
    )
    destination.write_text(
        f"""<!doctype html>
<html lang="en">
<head>
  <meta charset="utf-8">
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <title>NASFS documentation</title>
</head>
<body>
  <main>
    <h1>NASFS documentation</h1>
    <ul>
{links}
    </ul>
  </main>
</body>
</html>
""",
        encoding="utf-8",
    )


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("output", type=Path)
    output = parser.parse_args().output.resolve()
    output.mkdir()
    entries = []
    for label, path, object_id in snapshots():
        supports_docs = subprocess.run(
            ["git", "cat-file", "-e", f"{object_id}:docs/Docs.cmake"],
            stderr=subprocess.DEVNULL,
        ).returncode == 0
        if not supports_docs:
            print(f"Skipping {label}: no Doxygen configuration", flush=True)
            continue
        print(f"Building {label} at {object_id}", flush=True)
        build_snapshot(object_id, output / path)
        entries.append((label, path))

    if not (output / "main/index.html").is_file():
        raise SystemExit("The origin/main documentation build is required.")
    entries.sort(key=lambda entry: ({"main": 0, "dev": 1}.get(entry[1], 2), entry[0]))
    write_index(output / "index.html", entries)
    subprocess.run(["python3", "docs/check-html.py", output], check=True)


if __name__ == "__main__":
    main()
