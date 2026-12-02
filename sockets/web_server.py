import os
from http.server import BaseHTTPRequestHandler, HTTPServer
from pathlib import Path
import subprocess
import sys
from urllib.parse import urlsplit

HOST = "127.0.0.1"
PORT = 8080
MAX_BODY = 4096
CGI_SCRIPT = Path(__file__).resolve().parent / "cgi" / "hello.py"
TEXT_TYPE = "text/plain; charset=utf-8"


class LabHandler(BaseHTTPRequestHandler):
    def reply(self, status, body, content_type=TEXT_TYPE):
        self.send_response(status)
        self.send_header("Content-Type", content_type)
        self.send_header("Content-Length", str(len(body)))
        self.end_headers()
        self.wfile.write(body)

    def do_GET(self):
        request = urlsplit(self.path)

        if request.path == "/":
            self.reply(200, b"Lab3 web server: GET request received.\n")
        elif request.path == "/cgi/hello":
            self.run_cgi(request.query)
        else:
            self.send_error(404)

    def do_POST(self):
        if urlsplit(self.path).path != "/submit":
            self.send_error(404)
            return

        length_header = self.headers.get("Content-Length")
        if length_header is None:
            self.send_error(411)
            return

        try:
            length = int(length_header)
        except ValueError:
            self.send_error(400, "Invalid Content-Length")
            return

        if length < 0:
            self.send_error(400, "Invalid Content-Length")
            return
        if length > MAX_BODY:
            self.send_error(413)
            return

        self.connection.settimeout(5)
        try:
            data = self.rfile.read(length)
        except TimeoutError:
            self.send_error(408)
            return

        if len(data) != length:
            self.send_error(400, "Incomplete request body")
            return

        text = data.decode("utf-8", errors="replace")
        self.reply(200, f"POST body: {text}\n".encode("utf-8"))

    def run_cgi(self, query):
        env = os.environ.copy()
        env["REQUEST_METHOD"] = "GET"
        env["QUERY_STRING"] = query

        try:
            result = subprocess.run(
                [sys.executable, "-X", "utf8", str(CGI_SCRIPT)],
                env=env,
                capture_output=True,
                check=True,
                timeout=3,
            )
        except (OSError, subprocess.SubprocessError):
            self.send_error(500, "CGI execution failed")
            return

        header, separator, body = result.stdout.partition(b"\n\n")
        if not separator or header != f"Content-Type: {TEXT_TYPE}".encode("ascii"):
            self.send_error(502, "Invalid CGI response")
            return

        self.reply(200, body)


if __name__ == "__main__":
    with HTTPServer((HOST, PORT), LabHandler) as server:
        print(f"[Server] Listening on http://{HOST}:{PORT}", flush=True)
        try:
            server.serve_forever()
        except KeyboardInterrupt:
            print("\n[Server] Stopped.")
