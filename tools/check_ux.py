"""Run the offline wireframe checks with a private headless Chrome profile."""
from pathlib import Path
import os,shutil,subprocess,sys,tempfile,re
root=Path(__file__).resolve().parents[1]
subprocess.run([sys.executable,root/'tools/ux_inventory.py','--check'],check=True)
chrome=os.getenv('CHROME') or shutil.which('google-chrome') or shutil.which('chromium') or r'C:\Program Files\Google\Chrome\Application\chrome.exe'
page=root/'docs/ux/index.html'
with tempfile.TemporaryDirectory(ignore_cleanup_errors=True) as tmp:
    profile=Path(tmp)
    target=profile/'check.html'
    html=page.read_text(encoding='utf8').replace('<head>',f'<head><base href="{page.as_uri()}">')
    test=(root/'tests/ux.js').read_text(encoding='utf8')
    target.write_text(html.replace('</body>',f'<script>{test}</script></body>'),encoding='utf8')
    proc=subprocess.run([chrome,'--headless','--disable-gpu','--no-first-run','--dump-dom',
                         '--user-data-dir='+str(profile/'chrome'),target.as_uri()],
                         capture_output=True,timeout=45,check=True,creationflags=getattr(subprocess,'CREATE_NO_WINDOW',0))
    title=re.search('<title>(.*?)</title>',proc.stdout.decode('utf8'))[1]
    print(title)
    if title!='PASS 76 design controls':sys.exit(1)
