#!/usr/bin/env python3
"""Minimal markdown -> html for the report print. Handles what the LevelQA
report emits: headings, tables, lists, rules, bold/italic, inline code.
usage: md2html.py in.md out.html "page title" """
import html
import re
import sys


def inline(text: str) -> str:
    out = html.escape(text, quote=False)
    out = re.sub(r"\\([|])", r"\1", out)
    out = re.sub(r"`([^`]+)`", r"<code>\1</code>", out)
    out = re.sub(r"\*\*([^*]+)\*\*", r"<strong>\1</strong>", out)
    out = re.sub(r"(?<!\*)\*([^*]+)\*(?!\*)", r"<em>\1</em>", out)
    return out


def convert(md: str, title: str) -> str:
    lines = md.splitlines()
    body = []
    index = 0
    while index < len(lines):
        line = lines[index]
        stripped = line.strip()
        if stripped.startswith("|"):
            rows = []
            while index < len(lines) and lines[index].strip().startswith("|"):
                rows.append(lines[index].strip())
                index += 1
            header = [c.strip() for c in rows[0].strip("|").split("|")]
            data = rows[2:] if len(rows) > 1 else []
            body.append("<table><thead><tr>" + "".join(f"<th>{inline(c)}</th>" for c in header) + "</tr></thead><tbody>")
            for row in data:
                cells = [c.strip() for c in row.strip("|").split("|")]
                body.append("<tr>" + "".join(f"<td>{inline(c)}</td>" for c in cells) + "</tr>")
            body.append("</tbody></table>")
            continue
        if stripped.startswith("### "):
            body.append(f"<h3>{inline(stripped[4:])}</h3>")
        elif stripped.startswith("## "):
            body.append(f"<h2>{inline(stripped[3:])}</h2>")
        elif stripped.startswith("# "):
            body.append(f"<h1>{inline(stripped[2:])}</h1>")
        elif stripped in ("---", "***"):
            body.append("<hr>")
        elif stripped:
            body.append(f"<p>{inline(stripped)}</p>")
        index += 1
    return f"""<!doctype html><html lang="en"><meta charset="utf-8"><title>{html.escape(title)}</title>
<style>
  :root {{ --ink:#e8e8e6; --dim:#9a9a95; --bg:#0b0b0c; --accent:#8ef0a8; --line:#26262a; }}
  body {{ margin:0; padding:40px 48px; background:var(--bg); color:var(--ink);
         font:14px/1.55 "IBM Plex Mono", ui-monospace, SFMono-Regular, Menlo, monospace; }}
  h1 {{ font-size:22px; margin:0 0 18px; letter-spacing:.02em; }}
  h2 {{ font-size:15px; margin:28px 0 10px; color:var(--accent); text-transform:uppercase; letter-spacing:.10em; }}
  h3 {{ font-size:13px; margin:20px 0 6px; color:var(--accent); }}
  p {{ margin:6px 0; color:var(--ink); }}
  em {{ color:var(--dim); }}
  code {{ color:var(--accent); }}
  table {{ border-collapse:collapse; margin:8px 0 14px; width:100%; }}
  th, td {{ border-bottom:1px solid var(--line); padding:5px 12px 5px 0; text-align:left; vertical-align:top; }}
  th {{ color:var(--dim); font-weight:400; text-transform:uppercase; font-size:11px; letter-spacing:.08em; }}
  hr {{ border:0; border-top:1px solid var(--line); margin:22px 0; }}
</style>
<body>{''.join(body)}</body></html>"""


if __name__ == "__main__":
    source, target = sys.argv[1], sys.argv[2]
    title = sys.argv[3] if len(sys.argv) > 3 else "Level QA report"
    with open(source, encoding="utf-8") as handle:
        page = convert(handle.read(), title)
    with open(target, "w", encoding="utf-8") as handle:
        handle.write(page)
    print(target, len(page), "bytes")
