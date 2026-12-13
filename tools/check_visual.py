"""Build the offline 0.12a comparison, run its browser checks and export the three views."""
from pathlib import Path
import os, re, shutil, subprocess, tempfile

root=Path(__file__).resolve().parents[1]
src=root/'docs/visual'
out=root/'results/v12a'
out.mkdir(parents=True,exist_ok=True)
page=(src/'index.html').read_text(encoding='utf8')
style=(src/'style.css').read_text(encoding='utf8')
page=page.replace('<link rel="stylesheet" href="style.css">','<style>'+style+'</style>')
for script in ['../ux/parameters.js','concepts.js']:
    js=(src/script).read_text(encoding='utf8')
    page=page.replace(f'<script src="{script}"></script>','<script>'+js+'</script>')
target=out/'SpatVerb-0.12a.html'
target.write_text(page,encoding='utf8')
chrome=os.getenv('CHROME') or shutil.which('google-chrome') or shutil.which('chromium') or r'C:\Program Files\Google\Chrome\Application\chrome.exe'
def run(width,height,*args):
    with tempfile.TemporaryDirectory(ignore_cleanup_errors=True) as tmp:
        return subprocess.run([chrome,'--headless','--no-first-run','--disable-gpu','--hide-scrollbars',
            '--force-device-scale-factor=1',f'--window-size={width},{height}','--user-data-dir='+tmp,*args],
            capture_output=True,timeout=40,check=True,creationflags=getattr(subprocess,'CREATE_NO_WINDOW',0))
with tempfile.TemporaryDirectory() as tmp:
    fixture=Path(tmp)/'test.html'
    test=(root/'tests/visual.js').read_text(encoding='utf8')
    fixture.write_text(page.replace('</body>','<script>'+test+'</script></body>'),encoding='utf8')
    for width,height in [(1300,940),(900,720)]:
        output=run(width,height,'--dump-dom',fixture.as_uri()).stdout.decode('utf8')
        title=re.search('<title>(.*?)</title>',output)[1]
        print(width,height,title)
        if title!='PASS 3 visual concepts': raise SystemExit(1)
for theme in ['studio','spatial','instrument']:
    dest=out/(theme+'.png')
    run(980,780,'--screenshot='+str(dest),target.as_uri()+'?capture#'+theme)
    data=dest.read_bytes()
    assert int.from_bytes(data[16:20],'big')==980 and int.from_bytes(data[20:24],'big')==780
    print(dest)
