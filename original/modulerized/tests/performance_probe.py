from playwright.sync_api import sync_playwright
from pathlib import Path
import json,time,statistics
versions=[('v2','http://127.0.0.1:8000/tres-caidas.html#dev'),('v3','http://127.0.0.1:8000/index.html#dev')]
order=['v2','v3','v3','v2']
urls=dict(versions);results=[]
with sync_playwright() as p:
 b=p.chromium.launch(headless=True,args=['--no-sandbox','--disable-dev-shm-usage','--use-gl=angle','--use-angle=swiftshader','--enable-unsafe-swiftshader','--ignore-gpu-blocklist'])
 try:
  for index,label in enumerate(order,1):
   ctx=b.new_context(viewport={'width':1200,'height':700},reduced_motion='reduce')
   page=ctx.new_page();errors=[];failed=[];responses=[]
   page.on('pageerror',lambda e:errors.append(str(e)))
   page.on('requestfailed',lambda r:failed.append(r.url))
   page.on('response',lambda r:responses.append(int(r.headers.get('content-length','0') or 0)))
   cdp=ctx.new_cdp_session(page);cdp.send('Network.enable');cdp.send('Network.setCacheDisabled',{'cacheDisabled':True})
   start=time.perf_counter()
   page.goto(urls[label],wait_until='domcontentloaded',timeout=90000)
   page.wait_for_function('window.G',timeout=90000)
   elapsed=(time.perf_counter()-start)*1000
   page.wait_for_timeout(500)
   state=page.evaluate('()=>({state:G.st,tab:document.body.dataset.tab,assets:globalThis.__TRES_CAIDAS_ASSETS__?.stats()||null})')
   row={'run':index,'version':label,'startupMs':round(elapsed),'requests':len(responses),'responseBytes':sum(responses),'state':state,'errors':errors,'failedRequests':failed}
   results.append(row);print(json.dumps(row),flush=True)
   ctx.close()
 finally:b.close()
summary={}
for label,_ in versions:
 vals=[r['startupMs'] for r in results if r['version']==label]
 summary[label]={'runs':vals,'medianMs':round(statistics.median(vals)),'meanMs':round(statistics.mean(vals)),'minMs':min(vals),'maxMs':max(vals)}
out={'environment':'Chromium headless / SwiftShader, 1200x700, reduced motion, cache disabled','order':order,'results':results,'summary':summary}
Path('/tmp/v3-performance.json').write_text(json.dumps(out,indent=2))
print('SUMMARY',json.dumps(summary),flush=True)
