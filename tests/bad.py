"""An archive that lies: passes everything on from Ubuntu's, and damages what it is told to"""
import http.server, urllib.request, sys, time
what=sys.argv[1]
class H(http.server.BaseHTTPRequestHandler):
    def do_GET(s):
        try: b=urllib.request.urlopen('http://archive.ubuntu.com'+s.path,timeout=60).read()
        except Exception as e: s.send_error(404); return
        if what=='sign' and 'Release' in s.path: b=b.replace(b'Ubuntu',b'Ubunti',1)
        if what=='deb' and s.path.endswith('.deb'): b=b[:-40]+bytes([b[-40]^1])+b[-39:]
        s.send_response(200); s.send_header('Content-Length',str(len(b))); s.end_headers(); s.wfile.write(b)
    def log_message(s,*a): pass
http.server.ThreadingHTTPServer(('0.0.0.0',8099),H).serve_forever()
