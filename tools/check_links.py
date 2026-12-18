"""Check repository-relative Markdown links and images."""
from pathlib import Path
import re
from urllib.parse import unquote, urlsplit

root = Path(__file__).resolve().parents[1]
broken = []
for path in [*root.glob("*.md"), *root.glob("docs/**/*.md")]:
    for href in re.findall(r"\]\(([^)]+)\)", path.read_text(encoding="utf-8")):
        url = urlsplit(href)
        if url.scheme or not url.path:
            continue
        target = (path.parent / unquote(url.path)).resolve()
        if not target.is_relative_to(root) or not target.exists():
            broken.append(f"{path.name} -> {href}")
if broken:
    raise SystemExit("\n".join(broken))
print("Local Markdown file links OK")
