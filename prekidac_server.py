#!/usr/bin/env python3
"""Web strana sa dugmicima za prekidac, dostupna samo preko Tailscale-a.
Svako dugme poziva komandu `prekidac` (BLE -> BT05 -> Arduino -> servo)."""
import hmac
import os
import secrets
import subprocess
import sys
import threading
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path

HOST = "127.0.0.1"  # samo lokalno; telefoni dolaze preko `tailscale serve` (HTTPS, samo tailnet)
PORT = 8780
PREKIDAC = str(Path(__file__).resolve().parent / "prekidac")
ALLOWED = {"1", "2", "0", "a", "b"}  # samo ove komande sme da posalje telefon
lock = threading.Lock()  # BT05 prima jednu komandu u isto vreme
# token van repoa; svaki uredjaj u tailnetu (i stari telefon) bez njega ne sme da pali/gasi
TOKEN_FILE = Path.home() / ".config" / "prekidac_token"


def load_token():
    try:
        return TOKEN_FILE.read_text().strip()
    except FileNotFoundError:
        tok = secrets.token_urlsafe(18)
        TOKEN_FILE.parent.mkdir(parents=True, exist_ok=True)
        fd = os.open(TOKEN_FILE, os.O_WRONLY | os.O_CREAT | os.O_EXCL, 0o600)
        with os.fdopen(fd, "w") as f:
            f.write(tok + "\n")
        return tok


TOKEN = ""


def token_ok(tok):
    return bool(TOKEN) and hmac.compare_digest((tok or "").strip().encode(), TOKEN.encode())

PAGE = """<!doctype html>
<html lang="sr"><head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<meta name="apple-mobile-web-app-capable" content="yes">
<meta name="apple-mobile-web-app-title" content="Prekidac">
<meta name="theme-color" content="#111">
<link rel="manifest" href="/manifest.json">
<link rel="icon" href="/icon-192.png">
<link rel="apple-touch-icon" href="/icon-192.png">
<title>Prekidac</title>
<style>
  body { margin: 0; font-family: system-ui, sans-serif; background: #111; color: #eee;
         min-height: 100vh; display: flex; flex-direction: column; justify-content: center; padding: 16px; box-sizing: border-box; }
  button { width: 100%; border: 0; border-radius: 16px; color: #fff; font-size: 1.6rem;
           font-weight: 600; padding: 28px 0; margin: 8px 0; }
  button:active { opacity: .7; }
  button:disabled { opacity: .4; }
  .on { background: #2e7d32; } .off { background: #c62828; }
  .row { display: flex; gap: 12px; } .row button { font-size: 1rem; padding: 16px 0; background: #444; }
  p { text-align: center; min-height: 1.4em; color: #aaa; }
</style></head><body>
<button class="on" onclick="send('1')">Upali</button>
<button class="off" onclick="send('2')">Ugasi</button>
<div class="row">
  <button onclick="send('a')">korekcija a</button>
  <button onclick="send('b')">korekcija b</button>
</div>
<p id="s"></p>
<script>
function token() {
  let t = localStorage.getItem('tok');
  if (!t) { t = (prompt('Token (~/.config/prekidac_token na racunaru):') || '').trim(); if (t) localStorage.setItem('tok', t); }
  return t;
}
async function send(c) {
  const s = document.getElementById('s');
  document.querySelectorAll('button').forEach(b => b.disabled = true);
  s.textContent = 'saljem...';
  try {
    const r = await fetch('/cmd/' + c, { method: 'POST', headers: { 'X-Token': token() || '' } });
    if (r.status === 401) localStorage.removeItem('tok');
    s.textContent = await r.text();
  } catch (e) {
    s.textContent = 'nema veze sa racunarom (Tailscale?)';
  }
  document.querySelectorAll('button').forEach(b => b.disabled = false);
}
</script></body></html>"""

MANIFEST = ('{"name":"Prekidac","short_name":"Prekidac","start_url":"/",'
            '"display":"standalone","background_color":"#111","theme_color":"#111",'
            '"icons":[{"src":"/icon-192.png","sizes":"192x192","type":"image/png"},'
            '{"src":"/icon-512.png","sizes":"512x512","type":"image/png"}]}')
# fiksna lista fajlova, putanja sa telefona nikad ne ide direktno na disk
ICONS = {p: (Path(__file__).resolve().parent / p[1:]).read_bytes()
         for p in ("/icon-192.png", "/icon-512.png")}


def run_cmd(c):
    """Vraca (http_status, tekst). Nepoznata komanda se odbija pre poziva."""
    if c not in ALLOWED:
        return 400, "nepoznata komanda"
    with lock:
        try:
            r = subprocess.run([PREKIDAC, c], capture_output=True, text=True, timeout=40)
        except subprocess.TimeoutExpired:
            return 504, "BT05 se nije javio na vreme"
    if r.returncode == 0:
        return 200, "gotovo"
    return 502, (r.stderr.strip() or "greska")


class Handler(BaseHTTPRequestHandler):
    def reply(self, status, body, ctype="text/plain; charset=utf-8"):
        data = body if isinstance(body, bytes) else body.encode()
        self.send_response(status)
        self.send_header("Content-Type", ctype)
        self.send_header("Content-Length", str(len(data)))
        self.end_headers()
        self.wfile.write(data)

    def do_GET(self):
        if self.path == "/":
            self.reply(200, PAGE, "text/html; charset=utf-8")
        elif self.path == "/manifest.json":
            self.reply(200, MANIFEST, "application/manifest+json")
        elif self.path in ICONS:
            self.reply(200, ICONS[self.path], "image/png")
        else:
            self.reply(404, "nema")

    def do_POST(self):
        if not self.path.startswith("/cmd/"):
            return self.reply(404, "nema")
        if not token_ok(self.headers.get("X-Token")):
            return self.reply(401, "pogresan token, pritisni ponovo")
        status, text = run_cmd(self.path[len("/cmd/"):])
        self.reply(status, text)


def selftest():
    # odbijanje nepoznatih komandi ne sme nikad da pozove prekidac
    for bad in ["", "w", "s", "12", "1;rm", "../x", "A"]:
        assert run_cmd(bad) == (400, "nepoznata komanda"), bad
    global TOKEN
    TOKEN = "abc"
    assert token_ok("abc") and token_ok(" abc ")
    for bad in [None, "", "ab", "abcd", "ABC"]:
        assert not token_ok(bad), bad
    TOKEN = ""
    assert not token_ok(""), "prazan token ne sme da prodje"
    print("selftest ok")


if __name__ == "__main__":
    if sys.argv[1:] == ["--test"]:
        selftest()
    else:
        TOKEN = load_token()
        ThreadingHTTPServer((HOST, PORT), Handler).serve_forever()
