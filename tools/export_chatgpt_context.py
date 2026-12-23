"""将项目知识库的指定段落导出为一份可上传的 Markdown。只读源码与 Git。"""

from datetime import date
import hashlib
from pathlib import Path
import re
import subprocess
import sys


ROOT = Path(__file__).resolve().parents[1]
DOCS = ROOT / "docs"
OUTPUT = DOCS / "CHATGPT_CONTEXT.md"
SOURCES = ("HANDOVER", "PROGRESS", "REQUIREMENTS", "ROBOMASTER_RULES_REFERENCE",
           "DECISIONS", "TEACHING_CONTEXT")
START = "<!-- context:start -->"
END = "<!-- context:end -->"


def read_section(name):
    """限定导出范围。标记错误时先报错，保留之前的导出文件。"""
    path = DOCS / (name + ".md")
    raw = path.read_text(encoding="utf-8-sig")
    if raw.count(START) != 1 or raw.count(END) != 1 or raw.index(END) < raw.index(START):
        raise ValueError(f"{path.name} 需要一对顺序正确的导出标记")
    section = raw.split(START, 1)[1].split(END, 1)[0].strip()
    if not section:
        raise ValueError(f"{path.name} 导出段为空")
    return raw, section


def source_digest(root):
    digest = hashlib.sha256()
    files = sorted(p for d in ("include", "src", "tests")
                   for p in (root / d).rglob("*")
                   if p.is_file() and p.suffix.lower() in {".h", ".hpp", ".cpp", ".cc", ".cxx", ".inl"})
    for path in files:
        digest.update(path.relative_to(root).as_posix().encode("utf-8") + b"\0")
        digest.update(hashlib.sha256(path.read_bytes()).digest())
    return digest.hexdigest()


def git_snapshot():
    """仅查看本地状态，折叠未跟踪目录并排除导出文件自身。"""
    def git(*args):
        data = subprocess.check_output(
            ["git", "--no-optional-locks", "-c", "core.quotePath=false", *args],
            cwd=ROOT, stderr=subprocess.PIPE, timeout=15)
        return data.decode("utf-8", errors="replace").rstrip()

    try:
        status = git("status", "--short", "--branch", "--untracked-files=normal",
                     "--", ".", ":(exclude)docs/CHATGPT_CONTEXT.md")
        try:
            head = git("rev-parse", "--short", "--verify", "HEAD")
        except subprocess.CalledProcessError:
            head = "无可读提交"
    except (OSError, subprocess.SubprocessError):
        return "Git 状态不可用，不能据此判断工作树是否干净。"
    return f"HEAD `{head}`。状态已排除导出文件自身，未跟踪目录折叠显示。\n\n```text\n{status}\n```"


def main():
    sections = []
    for name in SOURCES:
        raw, section = read_section(name)
        sections.append(section)
        if name == "PROGRESS":
            tested = re.search(r"<!-- tested-sha256: ([0-9a-f]{64}) -->", raw)

    current = source_digest(ROOT)
    if tested and tested.group(1) == current:
        evidence = "源码、头文件与测试的指纹符合最近核验记录。本次导出未运行测试。"
    else:
        evidence = ("**注意，当前源码与上次测试的对应关系未确认。** "
                    "文件可能已变化或不完整。下文进度与测试仅作历史参考，请先核对最新代码。")
    header = (
        "# RoboMaster 战术对抗模拟系统 · 新对话上下文\n\n"
        f"导出日期 {date.today().isoformat()}。请按下文的教学约定指导作者亲手开发。\n\n"
        f"{evidence}\n\n{git_snapshot()}"
    )
    footer = "摘自 " + "、".join(f"`docs/{name}.md`" for name in SOURCES) + "。请更新源文档后重新导出。"
    body = "\n\n".join([header, *sections, footer]) + "\n"

    # 检查内容摘要，避免直接覆盖手工改写过的上传稿。
    if OUTPUT.exists():
        previous = OUTPUT.read_text(encoding="utf-8-sig")
        text, marker, tail = previous.rpartition("\n<!-- export-sha256: ")
        if not marker or tail != hashlib.sha256(text.encode("utf-8")).hexdigest() + " -->\n":
            raise ValueError("上传稿有手工变更，请先保留变更并移回知识库，再移开旧稿")
    checksum = hashlib.sha256(body.encode("utf-8")).hexdigest()
    OUTPUT.write_bytes(f"{body}\n<!-- export-sha256: {checksum} -->\n".encode("utf-8"))
    print(f"Exported {OUTPUT}")
    print(f"Source SHA-256 {current}")


if __name__ == "__main__":
    try:
        main()
    except (OSError, ValueError) as exc:
        sys.exit(f"导出失败，{exc}")
