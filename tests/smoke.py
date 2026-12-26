from pathlib import Path
from playwright.sync_api import sync_playwright
with sync_playwright() as p:
 b=p.chromium.launch(channel='chrome')
 tab=b.new_page(viewport={'width':1120,'height':940});tab.set_default_timeout(1700)
 errors=[]; tab.on('pageerror',lambda e:errors.append(str(e)))
 tab.goto((Path(__file__).resolve().parents[1] / 'index.html').as_uri())

 for width in [390,320,820]:
  tab.set_viewport_size({'width':width,'height':870});assert tab.evaluate('document.documentElement.scrollWidth') == width, width
 tab.set_viewport_size({'width':1120,'height':940})
 def hit(s):tab.locator('#'+s).click()
 def skip(s):tab.evaluate("s=>{for(let i=0;i<s;i++){t-=1;tick()}}",s)
 def get(s):return tab.locator('#'+s).inner_text()
 hit('main');skip(21);assert get('phase')=='建议休息'
 hit('alt');skip(6);assert get('phase')=='再次提醒' and get('delay')=='1'
 hit('main');hit('move');skip(5);assert '确认休息' in get('main')
 hit('main');assert '换元' in get('hint') and get('done')=='1'
 hit('end')
 with tab.expect_download() as d: hit('export')
 assert '恢复原任务' in d.value.path().read_text(encoding='utf-8')
 hit('main');hit('real');tab.fill('#task','现实任务');hit('main');skip(10);assert get('still')=='—'
 hit('main');hit('main');assert get('done')=='0'
 hit('end')
 with tab.expect_download() as d: hit('export')
 daily=d.value.path().read_text(encoding='utf-8')
 assert '本地计时' in daily and '手动休息' in daily and '现实任务' in daily
 assert not errors, errors
 print('Local demo and daily timer passed')
 b.close()
