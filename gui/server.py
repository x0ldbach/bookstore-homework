"""Run with python3 gui/server.py from WSL. No third-party packages."""
import fcntl
import os
import re
import secrets
import signal
import time
from http.cookies import SimpleCookie
from threading import RLock
import errno
from html import escape
from urllib.parse import parse_qsl, urlsplit, urlencode
import shutil
import subprocess
import tempfile
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path

GUI = Path(__file__).resolve().parent
ROOT = GUI.parent
DEMO = """select 9780441172719
modify -name="Dune" -author="Frank_Herbert" -keyword="SciFi|Classic" -price=39.90
import 12 240
select 9780451524935
modify -name="1984" -author="George_Orwell" -keyword="Fiction|Classic" -price=28
import 8 120
select 9780132350884
modify -name="Clean_Code" -author="Robert_Martin" -keyword="Programming" -price=68
import 5 200
"""


DATA = GUI / "data"
FIELDS = ("isbn", "name", "author", "keyword", "price", "stock")
ARGS = {
    "su": "id password?", "register": "id password name", "logout": "",
    "passwd": "id old? password", "useradd": "id password role name",
    "delete": "id", "buy": "isbn quantity", "import": "quantity cost",
    "select": "isbn", "finance": "count?", "employee": "", "report": "",
    "log": "", "quit": "", "exit": "", "state": "", "list": "",
}


def command(action, args):
    if not isinstance(args, dict) or not isinstance(action, str):
        raise ValueError
    for value in args.values():
        if not isinstance(value, str) or not re.fullmatch(r"[!-~]{0,60}", value):
            raise ValueError
    if action in ("show", "modify"):
        keys = [k for k, value in args.items() if value]
        if action == "show" and (len(keys) > 1 or "price" in keys):
            raise ValueError
        parts = [action]
        for k in keys:
            v = args[k]
            if k == "target": continue
            if k not in FIELDS[:5] or '"' in v and k != "isbn":
                raise ValueError
            if k == "isbn":
                parts.append("-ISBN=" + v)
            elif k == "price":
                parts.append("-price=" + v)
            else:
                parts.append(f'-{k}="{v}"')
        return " ".join(parts)
    if action not in ARGS:
        raise ValueError
    parts = [{"finance": "show finance", "employee": "report employee",
              "report": "report finance"}.get(action, action)]
    for key in ARGS[action].split():
        value = args.get(key.rstrip("?"))
        if value:
            parts.append(value)
        elif not key.endswith("?"):
            raise ValueError
    return " ".join(parts)


class Store:
    def __init__(self, process):
        self.process = process
        self.lock = RLock()
        self.forms = {}
        self.messages = {}
        self.sessions = {}

    def send(self, sid, line):
        self.process.stdin.write(sid + "\t" + line + "\n")
        self.process.stdin.flush()
        lines = []
        while True:
            row = self.process.stdout.readline()
            if not row:
                raise RuntimeError("C++ 服务已停止")
            if row.startswith("\x1e"):
                ok, role, uid, name, depth, isbn = row[1:-1].split("\t")
                return dict(ok=ok == "1", role=int(role), id=uid, name=name,
                            depth=int(depth), selected=isbn, lines=lines)
            lines.append(row.rstrip("\n"))

    def run(self, sid, action, args):
        line = command(action, args)
        with self.lock:
            now = time.monotonic()
            for key, last in list(self.sessions.items()):
                if now - last > 1800:
                    self.send(key, "quit")
                    del self.sessions[key]
                    self.forms.pop(key, None)
                    self.messages.pop(key, None)
            if sid not in self.sessions:
                sid = secrets.token_hex(24)
            self.sessions[sid] = now
            if action in ("modify", "import"):
                current = self.send(sid, "state")
                if not current["selected"] or args.get("target") != current["selected"]:
                    return sid, dict(current, ok=False, error="选中的图书已变化，请刷新后重新选择。")
            result = self.send(sid, line)
            if action in ("show", "list"):
                result["books"] = [dict(zip(FIELDS, r.split("\t"))) for r in result.pop("lines") if r]
            if action in ("exit", "quit"):
                del self.sessions[sid]
            return sid, result


PAGES = {"login": "登录与注册", "register": "注册顾客", "books": "图书查询",
         "stock": "图书与进货", "account": "账号管理", "reports": "财务与日志",
         "buy": "购买图书", "quit": "结束会话", "remove": "确认删除"}
ROLES = {0: "游客", 1: "顾客", 3: "员工", 7: "店长"}
REPORTS = {"finance": "查询收支", "report": "财务报告", "employee": "员工报告", "log": "系统日志"}
LABELS = {"su": "登录", "logout": "注销", "quit": "结束会话", "register": "注册顾客",
          "useradd": "添加用户", "passwd": "修改密码", "delete": "确认删除", "buy": "确认购买",
          "select": "选书 / 建档", "modify": "保存修改", "import": "确认进货", **REPORTS}
ERRORS = {"su": "账号或密码错误，或无权免密切换。", "buy": "请检查购买数量及库存。",
          "register": "账号已存在或注册信息格式不正确。", "delete": "账号不存在或仍在登录中。",
          "modify": "请至少填写一项，检查 ISBN、关键词是否重复及价格格式。",
          "passwd": "请检查账号、旧密码和新密码。", "finance": "请核对笔数及交易总数。"}
SEARCH = {"": "模糊搜索", "isbn": "ISBN 精确", "name": "书名精确", "author": "作者精确", "keyword": "关键词精确"}


def hidden(name, value):
    return f'<input type="hidden" name="{name}" value="{escape(value)}">'


def field(key, title, hint="", required=True, value=""):
    limit = {"isbn": 20, "id": 30, "password": 30, "old": 30, "price": 13,
             "cost": 13, "quantity": 10, "count": 10}.get(key, 60)
    kind = "password" if key in ("password", "old") else "text"
    return (f'<label>{title}<input name="{key}" type="{kind}" maxlength="{limit}" '
            f'placeholder="{escape(hint)}" value="{escape(value)}" {"required" if required else ""}></label>')


class Page:
    """Build one HTML document. Each POST form carries the same single-use page token."""
    def __init__(self, user, token):
        self.user = user
        self.role = user["role"]
        self.token = token
        self.demo = (DATA / "demo").exists()

    def form(self, op, fields="", tip="", title="", cancel="", compact=False, label=""):
        heading = "" if compact else f'<h2>{title or LABELS[op]}</h2>'
        note = f'<p>{tip}</p>' if tip else ""
        back = f'<a href="/{cancel}">取消</a>' if cancel else ""
        style = "danger" if op in ("delete", "quit") else "primary"
        return (f'<form method="post" action="/{op}" class="{"" if compact else "card"}">'
                f'{hidden("token", self.token)}{heading}{note}{fields}'
                f'<button class="{style}">{label or LABELS[op]}</button>{back}</form>')

    def login(self):
        switch = self.role >= 3
        return self.form("su", field("id", "用户 ID") +
                         field("password", "密码", "切换到低权限账号时可留空" if switch else "", not switch),
                         "注销可返回上一层账号。" if self.role else "",
                         "切换账号" if self.role else "登录书店")

    def registration(self, add=False):
        fields = field("id", "用户 ID") + field("password", "密码") + field("name", "显示名", "最多 30 个可见 ASCII 字符")
        if add:
            staff = '<option value="3">员工</option>' if self.role == 7 else ""
            fields += f'<label>权限<select name="role"><option value="1">顾客</option>{staff}</select></label>'
        return self.form("useradd" if add else "register", fields, "账号和密码限 1–30 位字母、数字或下划线。")

    def welcome(self, register):
        tabs = "".join(f'<a class="{"primary" if active else ""}" href="/{url}">{text}</a>'
                       for url, text, active in [("login", "账号登录", not register), ("register", "注册顾客", register)])
        hint = "<b>演示库初始店长账号 root，密码 sjtu</b>" if self.demo else ""
        return (f'<div class="welcome"><section><div class="row">{tabs}</div>'
                f'{self.registration() if register else self.login()}</section>'
                '<div class="card hero"><h2>Bookstore</h2><p>登录后可检索书目、查看库存和购买图书。'
                f'员工可管理书目与进货，店长可查看财务及操作记录。</p>{hint}'
                '<div class="books">' + '<i></i>' * 7 + '</div></div></div>')

    def accounts(self):
        admin = self.role == 7
        fields = (field("id", "用户 ID", value=self.user["id"]) +
                  field("old", "旧密码", "店长可留空" if admin else "", not admin) + field("password", "新密码"))
        cards = self.login() + self.form("passwd", fields) + self.registration()
        if self.role >= 3:
            cards += self.registration(True)
        if admin:
            cards += ('<form class="card" method="get" action="/remove"><h2>删除用户</h2>' +
                      field("id", "要删除的用户 ID") + '<button class="danger">删除用户</button></form>')
        return f'<div class="grid">{cards}</div>'

    def stock(self):
        cards = self.form("select", field("isbn", "ISBN", "最多 20 位"), "不存在的 ISBN 会建立新书。")
        isbn = self.user["selected"]
        if isbn:
            target = hidden("target", isbn)
            info = f'当前选中 <b>{escape(isbn)}</b>。'
            fields = "".join(field(k, label, hint, False) for k, label, hint in [
                ("isbn", "新 ISBN", "留空不改"), ("name", "书名", ""), ("author", "作者", ""),
                ("keyword", "关键词", "多个词用 | 分隔"), ("price", "单价（元）", "")])
            cards += self.form("modify", target + fields, info + "只填要修改的项，使用无空格的可见 ASCII 字符。")
            cards += self.form("import", target + field("quantity", "进货数量", "正整数") +
                               field("cost", "总成本（元）", "整批进货金额"), info)
        return f'<div class="grid">{cards}</div>'

    def catalog(self, rows, key, q):
        options = "".join(f'<option value="{k}" {"selected" if key == k else ""}>{v}</option>'
                          for k, v in SEARCH.items())
        search = (f'<form class="row" method="get" action="/books"><select name="key" aria-label="查询方式">{options}</select>'
                  f'<input type="search" name="q" aria-label="搜索图书" value="{escape(q)}" placeholder="ISBN、书名、作者或关键词">'
                  '<button class="primary">查询</button><a href="/books">刷新全部</a></form>')
        selected = self.user["selected"]
        info = "　当前选中 " + escape(selected) if selected else ""
        search += f'<p>共 {len(rows)} 种图书{info}</p>'
        if not rows:
            return search + '<div class="card">没有匹配的图书。</div>'
        table = ['<div class="sheet"><table><thead><tr><th>书名 / ISBN</th><th>作者</th><th>关键词</th>'
                 '<th>单价</th><th>库存</th><th>操作</th></tr></thead><tbody>']
        for b in rows:
            isbn = b["isbn"]
            url = urlencode({"isbn": isbn})
            controls = f'<a class="primary" href="/buy?{url}">购买</a>'
            if self.role >= 3:
                controls += self.form("select", hidden("isbn", isbn), compact=True, label="选中编辑")
            cells = "".join(f'<td>{escape(b[k])}</td>' for k in FIELDS[2:])
            table.append(f'<tr class="{"selected" if isbn == selected else ""}"><td><b>{escape(b["name"] or "未命名")}</b>'
                         f'<span>{escape(isbn)}</span></td>{cells}<td>{controls}</td></tr>')
        return search + "".join(table) + "</tbody></table></div>"

    def purchase(self, rows, isbn):
        for b in rows:
            if b["isbn"] == isbn:
                info = f'{escape(isbn)} · ¥{escape(b["price"])} · 库存 {escape(b["stock"])}'
                return self.form("buy", hidden("isbn", isbn) + field("quantity", "购买数量", value="1"),
                                 info, escape(b["name"] or isbn), "books")
        return '图书已不存在。<a href="/books">返回书目</a>'

    def reports(self, output):
        summary = self.form("finance", field("count", "最近交易笔数", "留空查询全部，0 表示不查询交易", False),
                            "收支汇总包含历史交易。报告和日志统计本次服务运行期间的记录。")
        buttons = "".join(self.form(k, compact=True) for k in ("report", "employee", "log"))
        return summary + f'<div class="row">{buttons}</div>' + output

    def render(self, page, content, message, error):
        u = self.user
        tabs = ["books"] if self.role else ["login"]
        if self.role >= 3:
            tabs.append("stock")
        if self.role:
            tabs.append("account")
        if self.role == 7:
            tabs.append("reports")
        nav = "".join(f'<a href="/{k}" class="{"active" if k == page else ""}">{PAGES[k]}</a>' for k in tabs)
        who = f'<b>{escape(u["name"] or "未登录")}</b><br><span>{ROLES[self.role]}'
        actions = ""
        if self.role:
            who += f' · {escape(u["id"])} · 第 {u["depth"]} 层'
            actions = self.form("logout", compact=True, label="注销并返回" if u["depth"] > 1 else "注销")
            actions += '<a href="/quit">结束会话</a>'
        notice = f'<div role="status" class="message {"error" if error else ""}">{escape(message)}</div>' if message else ""
        return (GUI / "index.html").read_text().format(
            title=PAGES[page], content=content, message=notice, nav=nav, who=who+"</span>", actions=actions,
            mode="独立演示库 · 更改会保存" if self.demo else "独立数据副本").encode()


class Handler(BaseHTTPRequestHandler):
    def reply(self, body, mime="text/html", location=None):
        self.send_response(303 if location else 200)
        if location:
            self.send_header("Location", location)
        self.send_header("Content-Type", mime + "; charset=utf-8")
        self.send_header("Content-Length", str(len(body)))
        self.send_header("Cache-Control", "no-store")
        self.send_header("Content-Security-Policy", "default-src 'none'; style-src 'self'; form-action 'self'; frame-ancestors 'none'")
        if getattr(self, "sid", None):
            self.send_header("Set-Cookie", f"book_{self.server.server_port}={self.sid}; Path=/; HttpOnly; SameSite=Strict")
        self.end_headers()
        self.wfile.write(body)

    def call(self, action, args=None):
        self.sid, result = self.server.store.run(self.sid, action, args or {})
        return result

    def start_page(self):
        cookie = SimpleCookie(self.headers.get("Cookie", "")).get(f"book_{self.server.server_port}")
        self.sid = cookie.value if cookie else None
        return self.call("state")

    def view(self, page, params):
        user = self.start_page()
        store = self.server.store
        role = user["role"]
        if not role:
            page = "register" if page == "register" else "login"
        elif page in ("", "login", "register") or (page == "stock" and role < 3) or (
                page in ("reports", "remove") and role != 7):
            page = "books"
        token = secrets.token_hex(16)
        forms = store.forms.setdefault(self.sid, [])
        forms[:] = forms[-15:] + [token]
        ui = Page(user, token)
        message, error, output = store.messages.pop(self.sid, ("", False, ""))
        if page in ("login", "register"):
            content = ui.welcome(page == "register")
        elif page == "account":
            content = ui.accounts()
        elif page == "stock":
            content = ui.stock()
        elif page == "reports":
            content = ui.reports(output)
        elif page == "quit":
            content = ui.form("quit", tip="确认退出当前浏览器的全部登录层级？", cancel="books")
        elif page == "remove":
            uid = params.get("id", "")
            content = ui.form("delete", hidden("id", uid), f"确认删除账号 {escape(uid)}？此操作无法撤销。", cancel="account")
        elif page == "buy":
            content = ui.purchase(self.call("list")["books"], params.get("isbn"))
        else:
            key, q = params.get("key", ""), params.get("q", "")
            try:
                if key not in SEARCH:
                    raise ValueError
                result = self.call("show" if "q" in params else "list", {key: q} if key and q else {})
                if not result["ok"]:
                    raise ValueError
                rows = result["books"]
                if not key and q:
                    rows = [b for b in rows if any(q.lower() in b[k].lower() for k in FIELDS[:4])]
            except ValueError:
                rows, message, error = [], "请检查精确查询的字符、格式及长度。", True
            content = ui.catalog(rows, key, q)
        return ui.render(page, content, message, error)

    def do_GET(self):
        path = urlsplit(self.path)
        if path.path == "/style.css":
            return self.reply((GUI / "style.css").read_bytes(), "text/css")
        page = path.path[1:]
        if page and page not in PAGES:
            return self.send_error(404)
        try:
            params = dict(parse_qsl(path.query, keep_blank_values=True, max_num_fields=8))
            with self.server.store.lock:
                body = self.view(page, params)
        except ValueError:
            return self.send_error(400)
        except (RuntimeError, OSError):
            return self.send_error(500, "Check the Bookstore process")
        self.reply(body)

    def submit(self, op, args):
        user = self.start_page()
        store = self.server.store
        tokens = store.forms.get(self.sid, [])
        token = args.pop("token", "")
        if token not in tokens:
            store.messages[self.sid] = ("页面已失效或已提交，请重新操作。", True, "")
            return "/"
        tokens.remove(token)
        if op in REPORTS:
            url = "/reports"
        elif op in ("import", "modify", "select"):
            url = "/stock"
        elif op in ("su", "register", "passwd", "delete", "useradd"):
            url = "/account" if user["role"] else "/login"
        else:
            url = "/books"
        try:
            result = self.call(op, args)
        except ValueError:
            result = dict(ok=False, error="请检查必填项。仅支持无空格的可见 ASCII 字符。")
        output = ""
        if not result["ok"]:
            message = result.get("error") or ERRORS.get(op, "请检查输入格式及账号权限。")
            if op == "register" and not user["role"]:
                url = "/register"
            if op == "buy":
                url = "/buy?" + urlencode({"isbn": args.get("isbn", "")})
        elif op == "quit":
            store.forms.pop(self.sid, None)
            store.messages.pop(self.sid, None)
            return "/login"
        elif op in REPORTS:
            text = "\n".join(result["lines"]).strip()
            if op == "finance":
                text = text.replace("+ ", "收入 ¥").replace(" - ", "    支出 ¥") or "未选择交易"
            output = f'<div class="card"><h2>{REPORTS[op]}</h2><pre>{escape(text)}</pre></div>'
            message = ""
        else:
            message = LABELS[op] + "成功"
            if op == "buy":
                message = "购买成功，合计 ¥" + result["lines"][0]
            if op in ("su", "logout"):
                store.forms.pop(self.sid, None)
                url = "/books" if result["role"] else "/login"
        store.messages[self.sid] = (message, not result["ok"], output)
        return url

    def do_POST(self):
        host, port = self.headers.get("Host"), self.server.server_port
        op = self.path[1:]
        if (op not in LABELS or host not in (f"127.0.0.1:{port}", f"localhost:{port}")
                or self.headers.get("Origin", "http://" + host) != "http://" + host
                or self.headers.get_content_type() != "application/x-www-form-urlencoded"):
            return self.send_error(403)
        try:
            size = int(self.headers.get("Content-Length", "0"))
            if not 0 < size <= 4096:
                raise ValueError
            args = dict(parse_qsl(self.rfile.read(size).decode(), keep_blank_values=True, max_num_fields=12))
            with self.server.store.lock:
                location = self.submit(op, args)
        except ValueError:
            return self.send_error(400)
        except (RuntimeError, OSError):
            return self.send_error(500, "Check the Bookstore process")
        self.reply(b"", location=location)


def main():
    os.umask(0o077)
    DATA.mkdir(exist_ok=True)
    with (DATA / "lock").open("w") as lock, tempfile.TemporaryDirectory() as build:
        try:
            fcntl.flock(lock, fcntl.LOCK_EX | fcntl.LOCK_NB)
        except BlockingIOError:
            raise SystemExit("服务已在运行，请打开 " + (DATA / "url").read_text())
        binary = Path(build) / "bridge"
        subprocess.run(["g++", "-std=c++17", "-I", ROOT / "src", GUI / "bridge.cpp",
                        "-o", binary], check=True)
        first = not (DATA / "user.dat").exists()
        if first:
            for file in ROOT.glob("*.dat"):
                shutil.copyfile(file, DATA / file.name)
        if first and not (DATA / "book.dat").exists() and not (DATA / "user.dat").exists():
            (DATA / "demo").touch()
            subprocess.run([binary], cwd=DATA, input="".join("seed\t"+s+"\n" for s in
                           ["su root sjtu", *DEMO.splitlines(), "quit"]),
                           text=True, stdout=subprocess.DEVNULL, check=True)
        try:
            server = ThreadingHTTPServer(("127.0.0.1", 8000), Handler)
        except OSError as exc:
            if exc.errno != errno.EADDRINUSE:
                raise
            server = ThreadingHTTPServer(("127.0.0.1", 0), Handler)
        url = f"http://127.0.0.1:{server.server_port}"
        (DATA / "url").write_text(url)
        with server, subprocess.Popen([binary], cwd=DATA, text=True, start_new_session=True,
                                      stdin=subprocess.PIPE, stdout=subprocess.PIPE) as process:
            server.store = Store(process)
            print(url, " (Ctrl+C 停止)", flush=True)
            signal.signal(signal.SIGTERM, signal.default_int_handler)
            try:
                server.serve_forever()
            except KeyboardInterrupt:
                pass
            finally:
                with server.store.lock:
                    process.stdin.close()


if __name__ == "__main__":
    main()
