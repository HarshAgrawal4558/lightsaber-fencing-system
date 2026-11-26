#!/usr/bin/env python3
"""
server.py  --  Fencing Tournament local server
Run:  python server.py
Then open:  http://localhost:8080

Serves all files in this folder (index.html, etc.)
Also handles leaderboard persistence:
  GET  /leaderboard        -> returns leaderboard.json contents
  POST /leaderboard        -> saves request body to leaderboard.json
"""

import http.server
import json
import os

PORT       = 8080
LB_FILE    = os.path.join(os.path.dirname(__file__), 'leaderboard.json')


class Handler(http.server.SimpleHTTPRequestHandler):

    def log_message(self, fmt, *args):
        # Only log non-asset requests to keep terminal clean
        if not any(args[0].startswith(p) for p in ['/leaderboard']):
            super().log_message(fmt, *args)

    # ---- CORS headers on every response --------------------------------
    def send_cors(self):
        self.send_header('Access-Control-Allow-Origin',  '*')
        self.send_header('Access-Control-Allow-Methods', 'GET, POST, OPTIONS')
        self.send_header('Access-Control-Allow-Headers', 'Content-Type')

    def do_OPTIONS(self):
        self.send_response(204)
        self.send_cors()
        self.end_headers()

    # ---- GET /leaderboard ----------------------------------------------
    def do_GET(self):
        if self.path == '/leaderboard':
            if os.path.exists(LB_FILE):
                with open(LB_FILE, 'r') as f:
                    data = f.read()
            else:
                data = '{}'   # empty object on first run

            self.send_response(200)
            self.send_header('Content-Type', 'application/json')
            self.send_cors()
            self.end_headers()
            self.wfile.write(data.encode())
            return

        # All other GET requests served as normal files
        super().do_GET()

    # ---- POST /leaderboard ---------------------------------------------
    def do_POST(self):
        if self.path == '/leaderboard':
            length = int(self.headers.get('Content-Length', 0))
            body   = self.rfile.read(length).decode()

            # Validate JSON before writing
            try:
                json.loads(body)
            except json.JSONDecodeError:
                self.send_response(400)
                self.send_cors()
                self.end_headers()
                self.wfile.write(b'Bad JSON')
                return

            with open(LB_FILE, 'w') as f:
                f.write(body)

            self.send_response(200)
            self.send_header('Content-Type', 'text/plain')
            self.send_cors()
            self.end_headers()
            self.wfile.write(b'OK')
            print(f'[LB] Saved leaderboard.json ({len(body)} bytes)')
            return

        self.send_response(404)
        self.end_headers()


if __name__ == '__main__':
    os.chdir(os.path.dirname(os.path.abspath(__file__)))
    with http.server.HTTPServer(('', PORT), Handler) as httpd:
        print(f'Fencing server running at http://localhost:{PORT}')
        print(f'Leaderboard file: {LB_FILE}')
        print('Press Ctrl+C to stop.\n')
        try:
            httpd.serve_forever()
        except KeyboardInterrupt:
            print('\nServer stopped.')