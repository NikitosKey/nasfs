"""Add version navigation to a deployable copy of the Doxygen snapshots."""

import html
import os
import re
import shutil
import sys
from pathlib import Path
from urllib.parse import quote


MARKER = "<!-- NASFS_VERSION_SWITCHER -->"
PROJECT_NAME = re.compile(r'(<div id="projectname">[^<]*(?:<span[^>]*>[^<]*</span>)?)')
STYLE = "version-switcher.css"
RELEASE = re.compile(r"v(0|[1-9][0-9]*)\.(0|[1-9][0-9]*)\.(0|[1-9][0-9]*)")


def versions(root):
    available = [
        (label, root / folder)
        for label, folder in (("main", "main"), ("develop", "dev"))
        if (root / folder / "index.html").is_file()
    ]
    releases = []
    for folder in (root / "versions").glob("*/"):
        match = RELEASE.fullmatch(folder.name)
        if match and (folder / "index.html").is_file():
            releases.append((tuple(map(int, match.groups())), folder))
    available.extend((folder.name, folder) for _, folder in sorted(releases, reverse=True))
    return available


def relative_url(target, page):
    return html.escape(quote(Path(os.path.relpath(target, page.parent)).as_posix()))


def version_menu(current, page, same_path, available):
    if len(available) == 1:
        return f'<span class="nasfs-version">{html.escape(current)}</span>'
    links = []
    for label, folder in available:
        if label == current:
            continue
        target = folder / same_path
        if not target.is_file():
            target = folder / "index.html"
        links.append(f'<li><a href="{relative_url(target, page)}">{html.escape(label)}</a></li>')
    name = html.escape(current)
    return (
        f'<details class="nasfs-version"><summary aria-label="Documentation version: {name}">'
        f'{name}</summary><nav aria-label="Documentation versions"><ul>'
        + "".join(links)
        + "</ul></nav></details>"
    )


def render(root, stylesheet):
    available = versions(root)
    if not available:
        raise SystemExit("No documentation snapshots to deploy")

    for current, folder in available:
        shutil.copyfile(stylesheet, folder / STYLE)
        for page in folder.rglob("*.html"):
            body = page.read_text(encoding="utf-8")
            if MARKER not in body and not PROJECT_NAME.search(body):
                continue

            menu = version_menu(current, page, page.relative_to(folder), available)
            if MARKER in body:
                body = body.replace(MARKER, menu, 1)
            else:
                # Previously published Doxygen snapshots lack the marker.
                body = PROJECT_NAME.sub(lambda match: match[0] + menu, body, count=1)
            style_url = relative_url(folder / STYLE, page)
            if f'href="{style_url}"' not in body:
                body = body.replace(
                    "</head>", f'<link rel="stylesheet" href="{style_url}">\n</head>', 1
                )
            page.write_text(body, encoding="utf-8")

    label, default = available[0]
    url = html.escape(quote(default.relative_to(root).as_posix()) + "/")
    (root / "index.html").write_text(
        f"""<!doctype html>
<html lang="en">
<head>
  <meta charset="utf-8">
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <meta http-equiv="refresh" content="0; url={url}">
  <title>NASFS documentation</title>
</head>
<body>
  <a href="{url}">Open NASFS documentation ({html.escape(label)})</a>
</body>
</html>
""",
        encoding="utf-8",
    )


if __name__ == "__main__":
    render(Path(sys.argv[1]).resolve(), Path("docs") / STYLE)
